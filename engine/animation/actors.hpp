#include "transition.hpp"
float guardMotion[4]{};
float eyelid(int hp, int index, float now) {
  if (hp <= 0)
    return .045f;
  return 1 - .94f * max(0.f, 1 - abs(remainder(now + index, 3.7f)) * 12);
}
bool shieldUnit(int i) { return (g.level > 0 || (divide::active()&&g.localTeam>=2)) && !role(i) && i == 1; }
bool rusher(int i) { return g.level > 0 && role(i) == 1 && !specialist(i); }
void guard(Guard &e, int index, int outfit = -1, float facing = 0,
           bool scared = false, bool hero = false, bool poseOnly = false,int teammate=-1) {
  bool speaking=teammate>=0 && crew::speech.who==teammate && crew::speech.revealing();
  bool local = outfit >= 0;
  State::Body plain{};
  Injury neutral{};
  neutral.facing = facing;
  Basis jointsLocal[22]{};
  auto &rig = local ? jointsLocal : bones[index];
  auto &body = local ? plain : g.bodies[index];
  int attachment = 0;
  auto &state = local ? neutral : g.injury[index];
  bool alien = !local && role(index) == 1,
       scientist = local || role(index) == 2;
  bool elite = specialist(index);
  // Field sentries lower the barrel on patrol and lift it into the shoulder
  // before firing. Use the same turn for the upper arms and weapon.
  float readyPitch=0;
  if(!local && !hero && divide::active() && g.localTeam && e.hp>0){
    readyPitch=.46f*(1-clamp(g.minds[index].scan,0.f,1.f));
    if(e.delay>3.02f)readyPitch-=.09f*(e.delay-3.02f)/.18f;
  }
  float breath = sin(clockTime * 3 + index) * .009f * (1 - e.fall);
  bool working =
      !local && scientist && (g.p - e.p).len() > 3.25f && g.fear < .1f;
  bool searching = g.level && !scientist && g.minds[index].mode == Search;
  float swipe = alien && e.hp > 0 ? clamp((e.delay - 1.18f) * 3, 0.f, 1.f) : 0;
  float shield = local ? (scared ? .8f : 0) : scientist ? min(1.f, g.fear) : 0;
  float lunge = alien && e.hp > 0 ? max(0.f, 1 - abs(e.delay - .18f) * 4) : 0;
  if (!local && e.hp > 0 && !g.level)
    state.facing = atan2(cam.x - e.p.x, cam.z - e.p.z);
  bool swimming = hero && immersed(e.p),
       useHands =
           hero && ((divide::active() &&
                     (divide::usingAxes() || divide::slopePose > .05f || divide::taking >= 0 || alpine::movement.roll>0)) ||
                    handTime > 0 || hacking || cut || heldCargo >= 0 ||
                    g.grip.mode || g.ride || swimming || g.sip || g.dropTime);
  auto world = [&](V p) {
    if (hero) {
      if(divide::active()){
        auto &m=alpine::movement;
        float brace=.25f*sin(m.stumble*pi)+.11f*alpine::gait*m.snow;
        p.y-=brace*clamp(p.y,0.f,1.f);
        p.z+=brace*max(0.f,p.y-.65f);
        p.x+=.055f*alpine::gait*gaitAxis.dot(X.yaw(state.facing))*max(0.f,p.y-.7f);
        p.z+=divide::edgeLean*(.065f+.025f*sin(clockTime*5))*max(0.f,p.y-.8f);
        if(g.grip.mode==2)p.z-=.27f*divide::swingTime*sin((.72f-divide::swingTime)*10)*max(0.f,1.45f-p.y);
      }
      if(divide::active()){
        float lean=useHands ? 0.f : alpine::runLean*.14f;
        p=(p-Y*.92f).pitch(-lean)+Y*.92f;
      }
      if(!useHands && !swimming){
        float shoulder=clamp((p.y-.94f)*2.6f,0.f,1.f);
        p=p.yaw((.047f-.122f*shoulder)*sin(bob)*alpine::gait*(1-alpine::raised));
      }
      p.y += alpine::gait * (.019f+.009f*alpine::runLean) * sin(2 * bob);
      p.x += alpine::gait * .022f * sin(bob);
      p = (p - Y * .94f)
              .pitch(-alpine::swim * .52f - alpine::gait * gaitLength * .31f -
                     alpine::gait * max(0.f, gaitLength - .3f) * .55f +
                     kick * alpine::motion.kickAngle) +
          Y * .94f;
      p.z -= kick * alpine::motion.kickDistance;
    }
    if (hero && g.ride) {
      p.y -= .68f;
      p.z -= .28f * (p.y - .5f);
    }
    if (hero && handTime > 0 && !typing && !hacking) {
      float bend = sin(min(1.f, handTime / .52f) * pi);
      p.y -= .21f * bend * min(p.y, 1.f);
      p.z += .34f * bend * max(0.f, p.y - .8f);
    }
    if (body.active)
      return rig[attachment].point(p);
    if (hero && slideLeft > 0) {
      float lean = sin(pi * slideLeft / .46f);
      p.z += lean * (.52f - p.y * .53f);
      p.y *= 1 - .22f * lean;
    }
    if (hero && crouch) {
      p.z += .22f * max(0.f, p.y - .85f);
      p.y -= .55f * clamp(p.y, 0.f, 1.f);
    }
    if (!local && g.finish[index].duration > 0) {
      auto &f = g.finish[index];
      float t = min(1.f, f.age / f.duration);
      t = t * (2 - t);
      bool knee = (f.joint >= 10 && f.joint <= 13) || f.joint >= 18;
      float upper = max(0.f, p.y - .85f);
      if (f.joint == 5)
        p.z -= t * (upper * .24f + max(0.f, p.y - 1.42f) * .76f);
      else if (knee) {
        p.x += (f.joint >= 18 ? .28f : -.28f) * t * p.y;
        p.y -= .48f * t * min(p.y, 1.f);
        p.z += .32f * t * upper;
      } else if (f.joint >= 6)
        p.x += (f.joint >= 14 ? -.62f : .62f) * t * upper;
      else {
        p.z += .55f * t * upper;
        p.y -= .3f * t * upper;
      }
    }
    if (speaking && p.y>1.5f)p.z+=.028f*sin(clockTime*12);
    if (local && !hero && !scared && p.y > 1.5f && (g.p - e.p).len() < 2.1f) {
      p.z += .15f * sin(clockTime * 4.8f) * max(0.f, p.y - 1.5f);
    }
    if (local && !hero && p.y > 1.5f) {
      p.x *= .86f;
      p.y = 1.52f + (p.y - 1.5f) * .91f;
      p.z *= .9f;
    }
    if (working)
      p.z += .145f * max(0.f, p.y - 1);
    if (searching && alien)
      p.y -= .17f * max(0.f, p.y - .7f);
    p.y -= shield * .23f * clamp(p.y, 0.f, 1.f);
    if (alien && rusher(index))
      p.y *= .84f;
    if (alien) {
      p.z += .14f * max(0.f, p.y - .85f) + .19f * swipe;
      p.y -= lunge * .14f * min(1.f, p.y);
    }
    p.y += breath * max(0.f, p.y - .8f);
    p.y += .022f * abs(sin(e.phase));
    p.z -= state.flinch * .1f * max(0.f, p.y - .9f);
    return e.p + p.pitch(e.fall * 1.50f).yaw(state.facing) +
           Y * (.15f * e.fall);
  };
  if (body.active)
    bindBody(index);
  else
    for (int b = 0; b < 22; b++) {
      auto pose = [&](V p) {
        int base = b >= 14 ? 14 : 6, s = base == 14 ? 1 : -1;
        float step = scientist && !local ? 0 : sin(e.phase) * s;
        if (b == 5 && (working || searching))
          p = pivot[5] +
              (p - pivot[5]).pitch(working ? -.25f : .15f * sin(clockTime * 4));
        if (b >= base + 4) {
          if (b >= base + 5 && (!hero || e.phase != 0))
            p = pivot[base + 5] +
                (p - pivot[base + 5]).pitch(max(0.f, cos(e.phase) * s) * .65f);
          p = pivot[base + 4] +
              (p - pivot[base + 4]).pitch(-.46f * step + .10f * s);
          p = pivot[base + 4] + (p - pivot[base + 4]).roll(s * .071f);
        } else if (b >= base) {
          V origin = pivot[base + 1];
          V elbow = origin + (pivot[base + 2] - origin)
                                 .roll(-s * (.66f + .65f * e.fall))
                                 .yaw(-s * 1.43f);
          if (b >= base + 2)
            p = elbow +
                (p - pivot[base + 2]).roll(s * (.20f - e.fall)).yaw(-s * 2.11f);
          else
            p = origin +
                (p - origin).roll(-s * (.66f + .65f * e.fall)).yaw(-s * 1.43f);
        }
        if (b >= base && b < base + 4) {
          float lower =
              hero        ? -g.look + alpine::reloadPose() * .68f - kick * .11f
              : speaking && s>0 ? .23f+.25f*sin(clockTime*7)
              : teammate>=0 && !scared && !e.phase && teammate<5 && (g.p-e.p).len()>3 ? .45f+.12f*sin(clockTime*3+teammate+s)
              : local     ? .98f - shield * 1.63f
              : working   ? .32f + .074f * sin(clockTime * 8 + s * 1.7f)
              : scientist ? 1.12f - shield * 1.87f -
                                (!local && g.step && s > 0 ? .91f : 0)
              : alien     ? .66f - swipe * 1.1f + .29f * step
                          : readyPitch;
          if (alien)
            p = pivot[base + 1] +
                (p - pivot[base + 1]).yaw(s * (.52f - .41f * swipe));
          p = pivot[base + 1] +
              (p - pivot[base + 1])
                  .pitch(-lower + .19f * step + .12f * state.flinch);
        }
        return world(p);
      };
      auto &o = rig[b];
      // Sample non-linear bends around the joint, not the actor origin.
      if ((hero && crouch) || (!local && g.finish[index].duration > 0)) {
        V a = b == 5 ? V{0, 1.67, 0} : pivot[b], c = pose(a);
        V u = (pose(a + X * .025f) - c) * 40,
          v = (pose(a + Y * .025f) - c) * 40,
          w = (pose(a + Z * .025f) - c) * 40;
        o = {c - u * a.x - v * a.y - w * a.z, u, v, w};
        continue;
      }
      V center = pose({});
      o = {center, pose(X) - center, pose(Y) - center, pose(Z) - center};
    }
  if (!body.active && e.hp > 0) {
    legs(rig, e, state.facing, hero,
         local ? e.phase == 0 : scientist || guardMotion[index] <= 0,
         alien && rusher(index) ? .84f : 1.f);
    if (useHands || (hero && alpine::climb>.001f)) {
      for (int side : {-1, 1}) {
        V p{side * .145f, 1.23f, .46f};
        if (g.grip.mode == 1) {
          auto contact = alpine::ladderContact(side, true);
          p = {side * .24f, contact.height, .395f - contact.pull};
        } else if (g.grip.mode)
          p = {side * .24f,
               1.67f + (g.grip.mode == 4
                            ? .24f * side * sin(g.p.y * alpine::motion.rung)
                        : g.grip.mode == 3
                            ? clamp(g.grip.top.y - g.p.y - 1.67f, -.81f, 0.f)
                            : .07f * side * sin((g.p.x + g.p.z) * 9)),
               .35f};
        else if (g.sip) {
          float sip = clamp(min(2.25f - g.sip, g.sip) * 1.7f, 0.f, 1.f);
          p = {side * .075f, 1.11f + sip * (side > 0 ? .4f : .21f),
               .38f - .13f * sip};
        } else if (swimming) {
          float t = clockTime * alpine::motion.stroke + (side < 0 ? pi : 0);
          p = {side * (.33f + .105f * sin(t)), 1.31f + .32f * sin(t),
               .24f + .42f * cos(t)};
        } else if (g.ride)
          p = {side * .38f, 1.9f, .18f};
        else if (typing || hacking || g.dropTime)
          p.y += .056f * sin(clockTime * 21 + side * 1.57f);
        else if (heldCargo < 0)
          p.y = .91f;
        V wrist = rig[side < 0 ? 9 : 17].point(pivot[side < 0 ? 9 : 17]);
        if (divide::active() && divide::taking >= 0 && side > 0) {
          reach(rig, side, divide::itemPath(divide::taking), state.facing);
          continue;
        }
        if(divide::usingAxes() && !handTime && !g.sip && !swimming){
          float lift=divide::stroke.lift(side);
          float strike=divide::chop(side);
          V palm=divide::anchored || g.grip.mode==4
              ? V{side*.23f,1.49f+.175f*lift,.20f-.105f*lift}
              : V{side*(.354f-.21f*strike),1.12f+.26f*strike,.23f+.25f*strike};
          if(divide::anchored || g.grip.mode==4){
            // Probe along the surface normal at blade height. The tip sits
            // 188 mm forward of the handle and 277 mm above the grip.
            float pitch=g.grip.mode ? 0.f : divide::facePitch;
            float offset=g.grip.mode ? 0.f : .425f;
            float lo=.05f, hi=.425f;
            auto inside=[&](float depth){
              V tip{palm.x,1.767f,depth+.248f-offset};
              V probe=e.p+tip.pitch(-pitch).yaw(state.facing);
              return divide::terrainAt(probe)>=probe.y;
            };
            if(divide::active() && !inside(lo) && inside(hi)){
              for(int j=0;j<6;++j){
                float mid=(lo+hi)*.5f;
                if(inside(mid))hi=mid;else lo=mid;
              }
              palm.z=hi+.018f-.105f*lift;
            }
          }
          reach(rig,side,e.p+palm.yaw(state.facing),state.facing);
          continue;
        }
        if (divide::active() && divide::slopePose > .05f && !g.grip.mode) {
          V h = divide::hold(e.p + X.yaw(state.facing) * (side * .23f),
                             1.51f + .19f * side * sin(g.p.y*alpine::motion.rung));
          V target=(h-e.p).yaw(-state.facing);
          target.z=clamp(target.z,.24f,.38f);
          target.y=clamp(target.y,1.29f,1.72f);
          h=e.p+target.yaw(state.facing);
          reach(rig, side, wrist + (h - wrist) * divide::slopePose,
                state.facing);
          continue;
        }
        bool transitioning =
            divide::active() &&
            (g.grip.mode || (!useHands && alpine::climb > .001f));
        if (transitioning) {
          auto &mix = alpine::gripMix;
          auto rung = alpine::ladderContact(side, true);
          V ladder{side * .24f, rung.height, .395f - rung.pull};
          V ledge{side * .24f, 1.65f + .04f * side * sin((g.p.x + g.p.z) * 9),
                  .35f};
          float pull = clamp(g.grip.progress, 0.f, 1.f);
          // Hold the lip while the root rises, releasing after the hips clear.
          V mantle{side*.23f,clamp(g.grip.top.y-g.p.y+.035f,.67f,1.69f),
                   .37f-.25f*pull};
          V axe{side * .24f,
                1.67f + .24f * side * sin(g.p.y * alpine::motion.rung), .35f};
          float total = mix[1] + mix[2] + mix[3] + mix[4] + mix[5];
          if (total > .001f)
            p = (ladder * mix[1] + ledge * (mix[2] + mix[5]) + mantle * mix[3] +
                 axe * mix[4]) *
                (1 / total);
        }
        reach(rig, side,
              wrist + (world(p) - wrist) * ((transitioning || g.grip.mode)
                                                ? alpine::climb
                                            : swimming ? alpine::swim
                                                       : 1.f),
              state.facing);
      }
    }
  }
  // Wrist targets follow the animated pelvis, including crouch and slope lean.
  V belt=rig[0].point(pivot[0]), lateral=X.yaw(state.facing);
  if(hero && !useHands && !poseOnly && !reloadTime){
    // Solve both hands against the same grip, independent of the leg cycle.
    V shoulders=(rig[7].point(pivot[7])+rig[15].point(pivot[15]))*.5f;
    V bore=Z.pitch(g.look+kick*alpine::motion.muzzleRise).yaw(state.facing);
    V grip=shoulders+lateral*.115f+bore*(.322f-.045f*kick)-Y*.044f;
    for(int side:{-1,1}){
      V wrist=side>0 ? grip : grip+bore*(g.weapon==0?.026f:.125f)-lateral*.046f-Y*.023f;
      float swing=side*sin(bob)*alpine::gait;
      V rest=belt+lateral*(side*.269f)+Y*(-.043f+.125f*alpine::runLean+.06f*swing*swing)
             +Z.yaw(state.facing)*(.10f+.20f*swing);
      reach(rig,side,rest+(wrist-rest)*alpine::raised,state.facing);
    }
  }
  float draw=clamp(drawTime/.21f,0.f,1.f);
  draw=draw*draw*(3-2*draw);
  if(hero && !useHands && draw>0 && !flash){
    for(int side:{-1,1}){
      V wrist=rig[side<0?9:17].point(pivot[side<0?9:17]);
      V grip=belt+lateral*(side*.225f)+Z.yaw(state.facing)*.145f+Y*.075f;
      reach(rig,side,wrist+(grip-wrist)*draw,state.facing);
    }
  }
  if (hero && !useHands && reloadTime > 0) {
    V hand = rig[17].point(pivot[17]), left = rig[9].point(pivot[9]);
    // Support-hand clip: release, clear receiver, reach pouch, seat and return.
    struct Key {float time, weight, pouch, drop;};
    constexpr Key keys[]={{0,0,0,0},{.14f,1,0,0},{.29f,1,0,.14f},
        {.43f,1,1,0},{.54f,1,1,0},{.69f,1,0,.13f},{.79f,1,0,0},
        {.84f,1,0,.023f},{1,0,0,0}};
    float t=clamp(1-reloadTime/guns[g.weapon].reload,0.f,1.f);
    int j=1;
    while(t>keys[j].time) ++j;
    auto a=keys[j-1], b=keys[j];
    float f=(t-a.time)/(b.time-a.time);
    f=f*f*(3-2*f);
    float angle=g.look-alpine::reloadPose()*.53f;
    V feed=hand+Z.pitch(angle).yaw(g.angle)*(g.weapon?.10f:0.f)
               -Y.pitch(angle).yaw(g.angle)*.115f;
    V pouch=belt-lateral*.205f+Z.yaw(state.facing)*.15f;
    V target=feed+(pouch-feed)*(a.pouch+(b.pouch-a.pouch)*f)
                 -Y*(a.drop+(b.drop-a.drop)*f);
    reach(rig,-1,left+(target-left)*(a.weight+(b.weight-a.weight)*f),state.facing);
  }
  if(hero && !poseOnly && divide::active())characterBlend.apply(rig,e.p,state.facing);
  if(hero && divide::active() && alpine::movement.roll>0){
    auto &m=alpine::movement;
    // Fold the spine and knees around their joints, then carry the
    // resulting pose through the shoulder roll without scaling the body.
    float t=1-m.roll;
    float tuck=clamp(min(t,1-t)*4.f,0.f,1.f);
    float bearing=atan2(m.rollAxis.x,m.rollAxis.z);
    auto rotate=[&](Basis &b,V centre,float angle){
      auto spin=[&](V v){return v.yaw(-bearing).pitch(angle).yaw(bearing);};
      b.o=centre+spin(b.o-centre);
      b.x=spin(b.x);b.y=spin(b.y);b.z=spin(b.z);
    };
    V hip=e.p+Y*.92f;
    for(int side:{-1,1}){
      int i=side<0?10:18;
      V foot=hip+X.yaw(bearing)*(side*.16f)-Y*.29f-m.rollAxis*.03f;
      V ankle=rig[i+2].point(pivot[i+2]);
      ankle=ankle+(foot-ankle)*tuck;
      V start=rig[i].point(pivot[i]);
      V knee=hinge(start,ankle,.43f,.40f,m.rollAxis);
      V r=X.yaw(bearing);
      for(int j=0;j<2;j++){
        V a=j?knee:start,y=(a-(j?ankle:knee)).unit(),z=r.cross(y).unit();
        rig[i+j]=jointFrame(a,pivot[i+j],y.cross(z),y,z);
      }
      rig[i+2]=rig[i+3]=jointFrame(ankle,pivot[i+2],r,Y,m.rollAxis);
    }
    for(int i:{1,2,3,4,5,6,7,8,9,14,15,16,17})
      rotate(rig[i],hip,-1.05f*tuck);
    rotate(rig[5],rig[5].point(pivot[5]),-.72f*tuck);
    for(int side:{-1,1}){
      int hand=side<0?9:17;
      V wrist=rig[hand].point(pivot[hand]);
      V target=hip+m.rollAxis*.22f+X.yaw(bearing)*(side*.19f);
      reach(rig,side,wrist+(target-wrist)*tuck,bearing);
    }
    V centre=hip+m.rollAxis*(.27f*tuck);
    for(auto &b:rig){
      rotate(b,centre,-2*pi*t*t*(3-2*t));
      b.o=b.o-Y*(.39f*tuck);
    }
  }
  if(teammate>=0 && !scared){
    // Keep hands outside the parka. The guide plants his staff, the operator
    // checks her radio and the climbers shift their axes while listening.
    for(int side:{-1,1}){
      float t=clockTime*(1.8f+.07f*teammate)+teammate;
      float stride=.12f*sin(e.phase)*side;
      V wrist{side*.264f,.924f+.014f*sin(t),.108f+stride};
      if(teammate==1 && side>0)wrist={.335f,1.10f,.26f};
      else if(speaking && side==(teammate%2? -1:1))
        wrist={side*.212f,1.29f+.065f*sin(t*3),.34f+.06f*cos(t*3)};
      else if(teammate<5 && side<0 && !e.phase)
        wrist={-.156f,1.19f+.043f*sin(t),.235f};
      else if(teammate>=5 && side>0)
        wrist={.31f,1.04f,.18f+stride};
      reach(rig,side,e.p+wrist.yaw(facing),facing);
    }
  }
  // Rotate the completed pose in the slope tangent frame. The view can
  // orbit freely without changing the contact frame or the blade angle.
  if(hero && divide::active() && !g.grip.mode && divide::facePitch>0){
    auto tilt=[&](V v){
      return v.yaw(-state.facing).pitch(-divide::facePitch).yaw(state.facing);
    };
    for(auto &joint:rig){
      joint.o=e.p+tilt(joint.o-e.p);
      if(divide::anchored)joint.o=joint.o-tilt(Z.yaw(state.facing))*.425f;
      joint.x=tilt(joint.x);
      joint.y=tilt(joint.y);
      joint.z=tilt(joint.z);
    }
  }
  if (poseOnly)
    return;
  gpu::skeleton(rig);
  auto region = [&](int b) {
    attachment = b;
    id = local ? 710 : 100 + index * 32 + b;
  };
  if (hero) {
    id = 710;
    alpine::avatar(rig, g.outfit.worn, true);
    V hand = rig[17].point(pivot[17]), axis = Z.pitch(g.look).yaw(g.angle);
    if(divide::usingAxes() && !handTime && !swimming && !g.sip && divide::taking<0){
      V f=Z.yaw(state.facing);
      Basis closed[22];
      copy_n(rig,22,closed);
      for(int side:{-1,1}){
        int k=side<0?9:17;
        float angle=divide::chop(side)*1.41f+divide::facePitch-.48f*divide::stroke.lift(side);
        V shaft=Y*cos(angle)+f*sin(angle), front=f*cos(angle)-Y*sin(angle);
        V palm=rig[k].point(pivot[k]), out=lateral*side;
        // In the authored fist the handle axis passes 60 mm beyond the wrist.
        closed[k]=jointFrame(palm,{side*.750f,1.405f,0},front*side,shaft,out*(-1.f));
        iceTool(palm+front*.060f,f,angle);
      }
      gpu::skeleton(closed);
      alpine::piece(113,closed);
      gpu::skeleton(rig);
    }
    if (g.sip)
      packageModel(hand - Y * .038f, g.snack, g.sip < 1.7f ? -.8f : 0,
                   g.sip < 1.7f);
    if(useHands && !divide::usingAxes() && g.weapon>=3){
      V grip=belt+lateral*.235f-Y*.04f;
      fieldGun(g.weapon,grip,Y*(-1.f),lateral);
    }
    if (!useHands) {
      axis = Z.pitch(g.look*alpine::raised-1.18f*(1-alpine::raised) + kick * alpine::motion.muzzleRise -
                     alpine::reloadPose() * .53f - draw*1.1f)
                 .yaw(g.angle);
      V up = Y.pitch(g.look*alpine::raised-1.18f*(1-alpine::raised) + kick * alpine::motion.muzzleRise -
                     alpine::reloadPose() * .53f - draw*1.1f)
                 .yaw(g.angle);
      fieldGun(g.weapon, hand, axis, up, kick, alpine::reloadPose(), true);
    }
    id = 0;
    return;
  }
  if (scientist || alien) {
    bool guide = local && outfit == 4;
    int variant = local ? outfit : g.level % 4;
    alpine::actorIndex = index;
    id = local ? 710 : 100 + index * 32;
    int model = guide ? 4 : alien ? (elite ? 6 : 5) : variant % 4;
    if(teammate>=0){
      const auto &kit=crew::cast[teammate];
      constexpr int styles[]={-1,0,-1,1,2,-1,3,-1,-1,-1,-1};
      constexpr int tones[]={1,0,0,2};
      int style=styles[teammate],tone=style<0?-1:tones[style];
      alpine::piece(style<0?13+kit.coat:119+style,rig);
      alpine::piece(25+kit.legs,rig);
      alpine::piece(37+kit.boots,rig);
      alpine::piece(49+kit.pack,rig);
      alpine::piece(101,rig,false,-1,false,false,tone);
      constexpr int hats[]={4,10,3,2,6,5,10,2,4,3,6};
      int hat=hats[teammate];
      alpine::piece(102+teammate,rig,false,hat,speaking,false,tone);
      int detail=style<0?-1:114+style;
      if(detail>=0){
        alpine::piece(detail,rig);
        if(teammate==6)alpine::piece(1,rig);
      }else{
        alpine::piece(100,rig,false,hat);
        alpine::piece(1+hat,rig);
      }
    }else alpine::piece(69 + model,rig,!local);
    // Climbing harness with twin belay loops attached to the pelvis.
    region(0);
    for(int side:{-1,1}){
      auto anchor=[&](float x,float y){return rig[0].point({x*side,y,.145f});};
      pipe(anchor(.045f,1.02f),anchor(.112f,.94f),.013,33);
      pipe(anchor(.112f,.94f),anchor(.14f,1.01f),.012,guide?110:4);
    }
    for (int hand : {9, 17}) {
      region(hand);
      V a = rig[hand].point(pivot[hand]);
      if(teammate<0)pipe(a, a + Y * .079, .054, 39);
      if (hand == 17 && guide) {
        pipe(a - Y * .97, a + Y * .96, .023, 4);
        pipe(a + Y * .93, a + Y * 1.09, .06, 94, 2);
      } else if(hand==17 && teammate>=0){
        if(teammate>=5)iceTool(a,Z.yaw(facing));
      } else if (hand == 17 && (alien || local)) {
        pipe(a - Y * .23, a + Y * .31, .018, 6);
        pipe(a + Y * .31 - X * .094, a + Y * .31 + X * .123, .027, 4);
      }
    }
    id = 0;
    return;
  }
  for (int i = 0; i + 2 < mesh.size(); i += 3) {
    Point points[3];
    int tile = 0, b = mesh[i].joint;
    for (int k = 0; k < 3; k++) {
      auto v = mesh[i + k];
      tile = int(v.u * 4) + 4 * int(v.v * 4);
      points[k] = {v.pose(rig), v.u * 4, v.v * 4, v.posedNormal(rig)};
    }
    region(b);
    int material=tile;
    if (b == 5 && tile == 8)
      material = index % 2 ? 1 : 9;
    if ((b == 10 || b == 18) && tile == 8 && index % 2)
      material = 9;
    if (b == 2 && tile==3 && points[0].p.y>e.p.y+1.18f)
      material = 8;
    if ((b == 7 || b == 15) && tile == 8)
      material = index % 2 ? 9 : 0;
    gpu::skinTriangle(&mesh[i]);
    tri(points[0], points[1], points[2], 32 + material,
        tile == 4 ? 2.1f : 1.55f);
  }
  auto face = [&](V p, float w, float h, int m) {
    quad(world(p), world(p + X * w) - world(p), world(p + Y * h) - world(p),
         32 + m, 1.35f);
  };
  region(2);
  face({-.145, 1.09, .129}, .29, .29, 8);
  region(0);
  for (float x : {-.13f, .02f})
    face({x, .94, .13}, .11, .115, 3);
  region(5);
  for (int s : {-1, 1}) {
    pipe(world({s * .083f, 1.58f, .067f}), world({s * .083f, 1.58f, .123f}),
         .035f, 39);
    pipe(world({s * .105f, 1.65f, 0}), world({s * .125f, 1.65f, 0}), .052f, 33);
  }
  face({-.048, 1.55, .159}, .096, .07, 5);
  face({-.091, 1.62, .122}, .182, .053, 4);
  if (g.level == 1 || g.level == 5) {
    // Heated collar and rebreather on ice patrol. Reflective shoulder webbing
    // on transit security.
    region(2);
    if (g.level == 1) {
      pipe(world({0, 1.41f, 0}), world({0, 1.52f, 0}), .198f, 81, 1.4f);
      for (float x : {-.115f, .115f})
        pipe(world({x, 1.14f, -.16f}), world({x, 1.45f, -.16f}), .065f, 4);
    } else {
      for (float x : {-.137f, .137f})
        pipe(world({x, 1.15f, .139f}), world({x, 1.43f, .112f}), .031, 110,
             1.7);
    }
    region(5);
  }
  if (shieldUnit(index) && e.hp > 0 && !state.arm) {
    id = 720 + index;
    auto plate = [&](float x, float y, float w, float h, int tile) {
      V a = world({x, y, .44f});
      quad(a, world({x + w, y, .44f}) - a, world({x, y + h, .44f}) - a, tile,
           1.54);
    };
    plate(-.39f, .48f, .78f, .90f, 120);
    plate(-.39f, 1.38f, .78f, .092f, 6);
    plate(-.39f, .4f, .78f, .08f, 4);
    region(5);
  }
  if (elite) {
    for (int s : {-1, 1})
      pipe(world({s * .16f, 1.45, 0}), world({s * .255f, 1.45, 0}), .104f, 55);
    pipe(world({0, 1.3, .57}), world({0, 1.3, 1.09}), .032, 39);
    pipe(world({0, 1.39, .55}), world({0, 1.39, .76}), .047, 42);
  }
  for (int b : {10, 18}) {
    region(b);
    float x = b == 10 ? -.094f : .094f;
    const auto &basis = bones[index][b];
    quad(basis.point({x - .059f, .447, .099}), basis.x * .118f, basis.y * .132f,
         33, 1.4f);
  }
  if (e.hp <= 0) {
    id = 0;
    return;
  }
  region(9);
  V grip=world({0,1.30f-.42f*sin(readyPitch),.45f*cos(readyPitch)});
  V bore=Z.pitch(-readyPitch).yaw(state.facing);
  int weapon=gunType(index);
  fieldGun(weapon,grip,bore,Y.pitch(-readyPitch).yaw(state.facing));
  if (weapon<3 && (!g.level || g.minds[index].mode == Engaged) && e.delay>1.59f){
    V tip=grip+bore*(weapon==0?.31f:weapon==1?.48f:.68f);
    pipe(tip,tip+bore*.16f,.093f,12,3);
  }
  id = 0;
}
V items[] = {{-3, 0, 6}, {3, 0, 13}, {-3, 3, 22}, {3, 3, 27}, {-2, 7, 39}};
V panel{0, 3, 29}, exitPort{0, 7, 46};
