#define NS_PRIVATE_IMPLEMENTATION
#define MTL_PRIVATE_IMPLEMENTATION
#define CA_PRIVATE_IMPLEMENTATION
#include <Foundation/Foundation.hpp>
#include <Metal/Metal.hpp>
#include <QuartzCore/QuartzCore.hpp>
#include "device.hpp"
namespace gpu {
static const char *source = R"(
#include <metal_stdlib>
using namespace metal;
struct Vertex{float4 p,tex;};
struct Globals{float4 viewport,projection,source,rows[3072];};
struct Out{float4 pos [[position]];float2 uv;float2 meta [[flat]];};
vertex Out projectScene(uint index [[vertex_id]],device const Vertex *mesh [[buffer(0)]],constant Globals& g [[buffer(1)]]){
 auto a=mesh[index];uint i=uint(a.p.w);a.p.w=1;
 float3 v=float3(dot(g.rows[i],a.p),dot(g.rows[i+1],a.p),dot(g.rows[i+2],a.p));
 return Out{float4(v.xy*g.projection.xy,v.z-.045f,v.z),a.tex.xy,a.tex.zw};
}
fragment float4 surfaceColor(Out o [[stage_in]],constant Globals& g [[buffer(1)]],texture2d<float,access::read> atlas [[texture(0)]],device const uint4 *mask [[buffer(2)]]){
 uint2 xy=uint2(clamp((o.pos.xy-g.viewport.xy)*g.viewport.zw,float2(0),float2(799,449)));
 uint4 hit=mask[xy.y*800+xy.x];
 if(hit.x!=uint(o.meta.y))discard_fragment();
 uint t=uint(o.meta.x);
 uint2 pos=uint2(t%16,t/16)*128u+uint2(fract(o.uv)*128.f);
 float3 col=atlas.read(pos).rgb*as_type<float>(hit.y);
 if(hit.w!=0u){
   float lens=g.projection.x*400.f;
   float3 p=float3((float(xy.x)-400.f)/lens,(225.f-float(xy.y))/lens,1.f)/as_type<float>(hit.z);
   float3 delta=g.source.xyz-p;
   float d2=dot(delta,delta);
   float shadow=0.f;
   for(int i=1;i<=9;i++){
     float3 a=p+delta*(float(i)*.095f);
     if(a.z<.15f)break;
     int2 uv=int2(400.f+lens*a.x/a.z,225.f-lens*a.y/a.z);
     if(uv.x<0||uv.y<0||uv.x>=800||uv.y>=450)break;
     float z=as_type<float>(mask[uv.y*800+uv.x].z);
     float gap=a.z-1.f/max(z,1e-7f);
     if(gap>.085f&&gap<.68f){
       int radius=1+i/3;
       for(int j=-1;j<=1;j++)for(int k=-1;k<=1;k++){
         int2 q=clamp(uv+int2(j,k)*radius,int2(0,0),int2(799,449));
         float w=as_type<float>(mask[q.y*800+q.x].z);
         float diff=a.z-1.f/max(w,1e-7f);
         if(diff>.065f&&diff<.78f)shadow+=1.f/9.f;
       }
       break;
     }
   }
   col*=1.f+g.source.w*(1.f-d2/49.f)/(1.f+.25f*d2)*(1.f-1.31f*shadow);
 }
 float fog=min(.97f,g.projection.w/(o.pos.w*o.pos.w+g.projection.w));
 col=mix(col,float3(142,163,168)/255.f,fog);
 if(g.projection.z>0)col=floor(saturate(col)*255.f/8.f)*(8.f/255.f);
 return float4(col,1);
})";

struct MetalDevice : Device {
  MTL::Device *dev = nullptr; // borrowed from the SDL layer
  NS::SharedPtr<MTL::RenderPipelineState> pipeline;
  NS::SharedPtr<MTL::Texture> sheet;
  const char *name() const override { return "METAL"; }
  bool init(SDL_Renderer *r, const uint32_t *data) {
    auto pool = NS::TransferPtr(NS::AutoreleasePool::alloc()->init());
    auto layer = static_cast<CA::MetalLayer *>(SDL_RenderGetMetalLayer(r));
    if (!layer || !(dev = layer->device()))
      return false;
    NS::Error *error = nullptr;
    auto str = [](const char *value) {
      return NS::String::string(value, NS::UTF8StringEncoding);
    };
    auto report = [&]() {
      if (error)
        SDL_Log("%s", error->localizedDescription()->utf8String());
      return false;
    };
    auto library =
        NS::TransferPtr(dev->newLibrary(str(source), nullptr, &error));
    if (!library)
      return report();
    auto vs = NS::TransferPtr(library->newFunction(str("projectScene")));
    auto ps = NS::TransferPtr(library->newFunction(str("surfaceColor")));
    if (!vs || !ps)
      return false;
    auto desc = NS::TransferPtr(MTL::RenderPipelineDescriptor::alloc()->init());
    desc->setVertexFunction(vs.get());
    desc->setFragmentFunction(ps.get());
    desc->colorAttachments()->object(0)->setPixelFormat(layer->pixelFormat());
    pipeline = NS::TransferPtr(dev->newRenderPipelineState(desc.get(), &error));
    if (!pipeline)
      return report();
    auto t = MTL::TextureDescriptor::texture2DDescriptor(
        MTL::PixelFormatBGRA8Unorm, atlasSide, atlasSide, false);
    sheet = NS::TransferPtr(dev->newTexture(t));
    if (!sheet)
      return false;
    sheet->replaceRegion(MTL::Region(0, 0, atlasSide, atlasSide), 0, data,
                         atlasSide * 4);
    return true;
  }
  bool draw(SDL_Renderer *r, const Frame &f) override {
    if (f.vertices.empty())
      return true;
    auto pool = NS::TransferPtr(NS::AutoreleasePool::alloc()->init());
    auto enc = static_cast<MTL::RenderCommandEncoder *>(
        SDL_RenderGetMetalCommandEncoder(r));
    if (!enc)
      return false;
    auto upload = [&](const void *data, size_t bytes) {
      return NS::TransferPtr(
          dev->newBuffer(data, bytes, MTL::ResourceStorageModeShared));
    };
    auto mesh = upload(f.vertices.data(), f.vertices.size() * sizeof(Vertex));
    auto mask = upload(f.visible.data(), f.visible.size() * sizeof(Pixel));
    auto constants = upload(&f.constants, sizeof(Globals));
    if (!mesh || !mask || !constants)
      return false;
    Vec v = f.constants.viewport;
    enc->setViewport(MTL::Viewport{v.x, v.y, width / v.z, height / v.w, 0, 1});
    enc->setCullMode(MTL::CullModeNone);
    enc->setRenderPipelineState(pipeline.get());
    enc->setVertexBuffer(mesh.get(), 0, 0);
    enc->setVertexBuffer(constants.get(), 0, 1);
    enc->setFragmentBuffer(constants.get(), 0, 1);
    enc->setFragmentBuffer(mask.get(), 0, 2);
    enc->setFragmentTexture(sheet.get(), 0);
    enc->drawPrimitives(MTL::PrimitiveTypeTriangle, NS::UInteger(0), f.vertices.size());
    return true;
  }
};
std::unique_ptr<Device> create(SDL_Renderer *r, const uint32_t *data) {
  auto d = std::make_unique<MetalDevice>();
  if (!d->init(r, data))
    return {};
  return d;
}
} // namespace gpu
