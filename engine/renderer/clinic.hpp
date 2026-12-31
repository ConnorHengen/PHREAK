// 25 cm samples in station space. Keep height slices contiguous for the scanline pass.
namespace clinic {
unsigned char field[32][96][64];
float base;
bool load(float altitude) {
  base=altitude;
  ifstream f("assets/divide/clinic.light",ios::binary);
  return f.read(reinterpret_cast<char*>(field),sizeof field) && f.peek()==EOF;
}
float gain(V p){
  float x=(p.x-1992)*4, z=(p.z-292)*4, y=(p.y-base-.045f)*4;
  if(x<=0 || x>=63 || z<=0 || z>=95 || y>=31 || y< -1)return 1;
  y=max(0.f,y);
  int i=int(x),j=int(z),k=int(y);
  float u=x-i,v=z-j,w=y-k;
  auto slice=[&](int h){
    auto row=[&](int r){
      auto a=field[h][r]+i;
      return a[0]+u*(a[1]-a[0]);
    };
    return (1-v)*row(j)+v*row(j+1);
  };
  float light=((1-w)*slice(k)+w*slice(k+1))/160.f;
  float fade=clamp(min({x,63-x,z,95-z,31-y})*.25f,0.f,1.f);
  return 1+fade*(light-1);
}
}
