#include "device.hpp"
#import <Metal/Metal.h>
#import <QuartzCore/CAMetalLayer.h>
namespace gpu {
static const char *source = R"(
#include <metal_stdlib>
using namespace metal;
struct Vertex{float4 p,tex;};
struct Globals{float4 viewport,projection,rows[3072];};
struct Out{float4 pos [[position]];float2 uv;float2 meta [[flat]];};
vertex Out projectScene(uint index [[vertex_id]],device const Vertex *mesh [[buffer(0)]],constant Globals& g [[buffer(1)]]){
 auto a=mesh[index];uint i=uint(a.p.w);a.p.w=1;
 float3 v=float3(dot(g.rows[i],a.p),dot(g.rows[i+1],a.p),dot(g.rows[i+2],a.p));
 return Out{float4(v.xy*g.projection.xy,v.z-.045f,v.z),a.tex.xy,a.tex.zw};
}
fragment float4 surfaceColor(Out o [[stage_in]],constant Globals& g [[buffer(1)]],texture2d<float,access::read> atlas [[texture(0)]],device const uint2 *mask [[buffer(2)]]){
 uint2 xy=uint2(clamp((o.pos.xy-g.viewport.xy)*g.viewport.zw,float2(0),float2(799,449)));
 uint2 hit=mask[xy.y*800+xy.x];
 if(hit.x!=uint(o.meta.y))discard_fragment();
 uint t=uint(o.meta.x);
 uint2 pos=uint2(t%16,t/16)*128u+uint2(fract(o.uv)*128.f);
 float3 col=atlas.read(pos).rgb*as_type<float>(hit.y);
 float fog=min(.96f,g.projection.w/(o.pos.w*o.pos.w));
 col=mix(col,float3(142,163,168)/255.f,fog);
 if(g.projection.z>0)col=floor(saturate(col)*255.f/8.f)*(8.f/255.f);
 return float4(col,1);
})";
struct MetalDevice : Device {
  id<MTLDevice> dev;
  id<MTLRenderPipelineState> pipeline;
  id<MTLTexture> sheet;
  const char *name() const override { return "METAL"; }
  bool init(SDL_Renderer *r, const uint32_t *data) {
    @autoreleasepool {
      CAMetalLayer *layer = (__bridge CAMetalLayer *)SDL_RenderGetMetalLayer(r);
      dev = layer.device;
      if (!dev)
        return false;
      NSError *error = nil;
      auto library =
          [dev newLibraryWithSource:[NSString stringWithUTF8String:source]
                            options:nil
                              error:&error];
      if (!library) {
        SDL_Log("%s", error.localizedDescription.UTF8String);
        return false;
      }
      MTLRenderPipelineDescriptor *desc = [MTLRenderPipelineDescriptor new];
      desc.vertexFunction = [library newFunctionWithName:@"projectScene"];
      desc.fragmentFunction = [library newFunctionWithName:@"surfaceColor"];
      desc.colorAttachments[0].pixelFormat = layer.pixelFormat;
      pipeline = [dev newRenderPipelineStateWithDescriptor:desc error:&error];
      if (!pipeline) {
        SDL_Log("%s", error.localizedDescription.UTF8String);
        return false;
      }
      auto t = [MTLTextureDescriptor
          texture2DDescriptorWithPixelFormat:MTLPixelFormatBGRA8Unorm
                                       width:atlasSide
                                      height:atlasSide
                                   mipmapped:NO];
      sheet = [dev newTextureWithDescriptor:t];
      [sheet replaceRegion:MTLRegionMake2D(0, 0, atlasSide, atlasSide)
               mipmapLevel:0
                 withBytes:data
               bytesPerRow:atlasSide * 4];
      return sheet != nil;
    }
  }
  bool draw(SDL_Renderer *r, const Frame &f) override {
    if (f.vertices.empty())
      return true;
    @autoreleasepool {
      auto enc = (__bridge id<MTLRenderCommandEncoder>)
          SDL_RenderGetMetalCommandEncoder(r);
      if (!enc)
        return false;
      // The SDL command buffer retains immutable uploads until the GPU is
      // finished.
      auto mesh = [dev newBufferWithBytes:f.vertices.data()
                                   length:f.vertices.size() * sizeof(Vertex)
                                  options:MTLResourceStorageModeShared];
      auto mask = [dev newBufferWithBytes:f.visible.data()
                                   length:f.visible.size() * sizeof(Pixel)
                                  options:MTLResourceStorageModeShared];
      auto constants = [dev newBufferWithBytes:&f.constants
                                        length:sizeof(Globals)
                                       options:MTLResourceStorageModeShared];
      if (!mesh || !mask || !constants)
        return false;
      Vec v = f.constants.viewport;
      MTLViewport vp = {v.x, v.y, width / v.z, height / v.w, 0, 1};
      [enc setViewport:vp];
      [enc setCullMode:MTLCullModeNone];
      [enc setRenderPipelineState:pipeline];
      [enc setVertexBuffer:mesh offset:0 atIndex:0];
      [enc setVertexBuffer:constants offset:0 atIndex:1];
      [enc setFragmentBuffer:constants offset:0 atIndex:1];
      [enc setFragmentBuffer:mask offset:0 atIndex:2];
      [enc setFragmentTexture:sheet atIndex:0];
      [enc drawPrimitives:MTLPrimitiveTypeTriangle
              vertexStart:0
              vertexCount:f.vertices.size()];
      return true;
    }
  }
};
std::unique_ptr<Device> create(SDL_Renderer *r, const uint32_t *data) {
  auto d = std::make_unique<MetalDevice>();
  if (!d->init(r, data))
    return {};
  return d;
}
} // namespace gpu
