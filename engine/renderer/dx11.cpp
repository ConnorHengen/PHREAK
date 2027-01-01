#include <cstring>
#define NOMINMAX
#include <d3d11.h>
#include <d3dcompiler.h>
#include <wrl/client.h>
#include "device.hpp"

namespace gpu {
using Microsoft::WRL::ComPtr;
static const char *shader = R"(
cbuffer Frame:register(b0){float4 viewport,projection,source,rows[3072];};
Texture2D<float4> atlas:register(t0);
Texture2D<uint4> visible:register(t1);
struct Out{float4 pos:SV_Position;float2 uv:TEXCOORD0;nointerpolation float2 meta:TEXCOORD1;};
Out vs(float4 p:POSITION,float4 tex:TEXCOORD0){
 uint i=uint(p.w);p.w=1;
 float3 v=float3(dot(rows[i],p),dot(rows[i+1],p),dot(rows[i+2],p));
 Out o;o.pos=float4(v.xy*projection.xy,v.z-.045,v.z);
 o.uv=tex.xy;o.meta=tex.zw;return o;
}
float4 ps(Out o):SV_Target{
 int2 xy=clamp(int2((o.pos.xy-viewport.xy)*viewport.zw),int2(0,0),int2(799,449));
 uint4 hit=visible.Load(int3(xy,0));
 if(hit.x!=uint(o.meta.y))discard;
 uint t=uint(o.meta.x);
 int2 pos=int2(t%16,t/16)*128+int2(frac(o.uv)*128);
 float3 col=atlas.Load(int3(pos,0)).rgb*asfloat(hit.y);
 if(hit.w!=0u){
   float lens=projection.x*400.f;
   float3 p=float3((float(xy.x)-400.f)/lens,(225.f-float(xy.y))/lens,1.f)/asfloat(hit.z);
   float3 delta=source.xyz-p;
   float d2=dot(delta,delta);
   float shadow=0.f;
   for(int i=1;i<=9;i++){
     float3 a=p+delta*(float(i)*.095f);
     if(a.z<.15f)break;
     int2 uv=int2(400.f+lens*a.x/a.z,225.f-lens*a.y/a.z);
     if(uv.x<0||uv.y<0||uv.x>=800||uv.y>=450)break;
     float z=asfloat(visible.Load(int3(uv,0)).z);
     float gap=a.z-1.f/max(z,1e-7f);
     if(gap>.085f&&gap<.68f){
       int radius=1+i/3;
       for(int j=-1;j<=1;j++)for(int k=-1;k<=1;k++){
         int2 q=clamp(uv+int2(j,k)*radius,int2(0,0),int2(799,449));
         float w=asfloat(visible.Load(int3(q,0)).z);
         float diff=a.z-1.f/max(w,1e-7f);
         if(diff>.065f&&diff<.78f)shadow+=1.f/9.f;
       }
       break;
     }
   }
   col*=1.f+source.w*(1.f-d2/49.f)/(1.f+.25f*d2)*(1.f-1.31f*shadow);
 }
 float fog=min(.97f,projection.w/(o.pos.w*o.pos.w+projection.w));
 col=lerp(col,float3(142,163,168)/255.,fog);
 if(projection.z>0)col=floor(saturate(col)*255./8.)*(8./255.);
 return float4(col,1);
})";
struct DX : Device {
  ComPtr<ID3D11Device> dev;
  ComPtr<ID3D11DeviceContext> ctx, commands;
  ComPtr<ID3D11VertexShader> vs;
  ComPtr<ID3D11PixelShader> ps;
  ComPtr<ID3D11InputLayout> layout;
  ComPtr<ID3D11RasterizerState> raster;
  ComPtr<ID3D11Buffer> constants, vertices;
  ComPtr<ID3D11Texture2D> mask;
  ComPtr<ID3D11ShaderResourceView> sheet, hits;
  UINT capacity = 0;
  const char *name() const override { return "D3D11"; }
  bool init(SDL_Renderer *r, const uint32_t *data) {
    dev.Attach(SDL_RenderGetD3D11Device(r));
    if (!dev)
      return false;
    dev->GetImmediateContext(&ctx);
    if (FAILED(dev->CreateDeferredContext(0, &commands)))
      return false;
    ComPtr<ID3DBlob> v, p;
    auto compile = [](const char *entry, const char *profile, ID3DBlob **out) {
      ComPtr<ID3DBlob> errors;
      HRESULT hr =
          D3DCompile(shader, strlen(shader), nullptr, nullptr, nullptr, entry,
                     profile, D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, out, &errors);
      if (FAILED(hr) && errors)
        SDL_Log("%s", (char *)errors->GetBufferPointer());
      return SUCCEEDED(hr);
    };
    if (!compile("vs", "vs_5_0", &v) || !compile("ps", "ps_5_0", &p))
      return false;
    D3D11_INPUT_ELEMENT_DESC input[] = {
        {"POSITION", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 0,
         D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 16,
         D3D11_INPUT_PER_VERTEX_DATA, 0}};
    if (FAILED(dev->CreateVertexShader(v->GetBufferPointer(),
                                       v->GetBufferSize(), nullptr, &vs)) ||
        FAILED(dev->CreatePixelShader(p->GetBufferPointer(), p->GetBufferSize(),
                                      nullptr, &ps)) ||
        FAILED(dev->CreateInputLayout(input, 2, v->GetBufferPointer(),
                                      v->GetBufferSize(), &layout)))
      return false;
    D3D11_RASTERIZER_DESC rs{};
    rs.FillMode = D3D11_FILL_SOLID;
    rs.CullMode = D3D11_CULL_NONE;
    rs.DepthClipEnable = TRUE;
    D3D11_BUFFER_DESC cb{};
    cb.ByteWidth = sizeof(Globals);
    cb.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    if (FAILED(dev->CreateRasterizerState(&rs, &raster)) ||
        FAILED(dev->CreateBuffer(&cb, nullptr, &constants)))
      return false;
    D3D11_TEXTURE2D_DESC t{};
    t.Width = t.Height = atlasSide;
    t.ArraySize = t.MipLevels = t.SampleDesc.Count = 1;
    t.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    t.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    D3D11_SUBRESOURCE_DATA init{data, atlasSide * 4, 0};
    ComPtr<ID3D11Texture2D> image;
    if (FAILED(dev->CreateTexture2D(&t, &init, &image)) ||
        FAILED(dev->CreateShaderResourceView(image.Get(), nullptr, &sheet)))
      return false;
    t.Width = width;
    t.Height = height;
    t.Format = DXGI_FORMAT_R32G32B32A32_UINT;
    return SUCCEEDED(dev->CreateTexture2D(&t, nullptr, &mask)) &&
           SUCCEEDED(dev->CreateShaderResourceView(mask.Get(), nullptr, &hits));
  }
  bool draw(SDL_Renderer *, const Frame &f) override {
    if (f.vertices.empty())
      return true;
    UINT bytes = UINT(f.vertices.size() * sizeof(Vertex));
    if (bytes > capacity) {
      D3D11_BUFFER_DESC b{};
      b.BindFlags = D3D11_BIND_VERTEX_BUFFER;
      b.ByteWidth = bytes + 65536;
      if (FAILED(dev->CreateBuffer(&b, nullptr,
                                   vertices.ReleaseAndGetAddressOf())))
        return false;
      capacity = b.ByteWidth;
    }
    ComPtr<ID3D11RenderTargetView> target;
    ctx->OMGetRenderTargets(1, &target, nullptr);
    if (!target)
      return false;
    auto c = commands.Get();
    c->OMSetRenderTargets(1, target.GetAddressOf(), nullptr);
    auto vp = f.constants.viewport;
    D3D11_VIEWPORT viewport{vp.x, vp.y, width / vp.z, height / vp.w, 0, 1};
    c->RSSetViewports(1, &viewport);
    c->RSSetState(raster.Get());
    D3D11_BOX range{0, 0, 0, bytes, 1, 1};
    c->UpdateSubresource(vertices.Get(), 0, &range, f.vertices.data(), 0, 0);
    c->UpdateSubresource(constants.Get(), 0, nullptr, &f.constants, 0, 0);
    c->UpdateSubresource(mask.Get(), 0, nullptr, f.visible.data(),
                         width * sizeof(Pixel), 0);
    UINT stride = sizeof(Vertex), zero = 0;
    c->IASetVertexBuffers(0, 1, vertices.GetAddressOf(), &stride, &zero);
    c->IASetInputLayout(layout.Get());
    c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    c->VSSetShader(vs.Get(), nullptr, 0);
    c->PSSetShader(ps.Get(), nullptr, 0);
    c->VSSetConstantBuffers(0, 1, constants.GetAddressOf());
    c->PSSetConstantBuffers(0, 1, constants.GetAddressOf());
    ID3D11ShaderResourceView *views[] = {sheet.Get(), hits.Get()};
    c->PSSetShaderResources(0, 2, views);
    c->Draw(UINT(f.vertices.size()), 0);
    ComPtr<ID3D11CommandList> list;
    if (FAILED(c->FinishCommandList(FALSE, &list)))
      return false;
    ctx->ExecuteCommandList(list.Get(), TRUE);
    return true;
  }
};
std::unique_ptr<Device> create(SDL_Renderer *r, const uint32_t *data) {
  auto d = std::make_unique<DX>();
  if (!d->init(r, data))
    return {};
  return d;
}
} // namespace gpu
