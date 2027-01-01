void communityTick(float dt){
 if(g.level==5 && !g.ruptured && g.p.z>=96 && g.p.z<=100 && abs(g.p.x)<14){
   g.ruptured=true;
   g.blast=2;
   g.alarm=5;
   for(int x=-12;x<=12;x+=3)fixtureBurst({float(x),18,104},Z*(-1),true);
   soundAt({0,16,105},69,1.45f,1,5);
   pad.pulse(3);
   hear({0,14,105},35);
   saveGame();
   announce("MAIN BURST   /   BRAKE HOUSE OR POOL");
 }
 g.blast=max(0.f,g.blast-dt);
 for (int i = 0; i < 4; i++) {
   if (g.bills[i] <= 0 || (g.p - g.guards[i].p).len() > 1.32f)
     continue;
   if (divide::active()) {
     if (divide::taking < 0 && !g.grip.mode && !g.dropTime &&
         !divide::riding() && !handTime)
       divide::beginTake(divide::wallet + i, divide::moneyAt(i));
     continue;
   }
   g.credits += g.bills[i];
   announce("CASH +" + to_string(g.bills[i]) + "   /   WALLET " +
            to_string(g.credits));
   g.bills[i]=0;
 }
 if(divide::active())return;
 for(int i=0;i<headCount;i++){
   auto &p=people[i];
   if(g.level!=p.district)continue;
   auto &s=g.resident(i);
   V here=positionAt(i),d=p.b-p.a,to=g.p-here;
   bool fear=panicAt(here),talk=to.len()<2.1f&&!fear;
   if(fear)s.back=(g.p-p.a).len()>(g.p-p.b).len();
   s.wait=max(0.f,s.wait-dt);
   float dir=s.back?-1.f:1.f;
   V look=talk?to:d*dir;
   if(!talk && (fear||!s.wait)){
     float prev=s.progress;
     s.progress=clamp(prev+dir*dt*(fear?2.65f:.83f)/d.len(),0.f,1.f);
     stepTrack(4+i,here,positionAt(i));
     s.phase+=abs(prev-s.progress)*d.len()*5;
     if(s.progress==0||s.progress==1){
       s.phase=0;
       if(!fear){s.back=!s.back;s.wait=2+i%4;}
     }
   }else{
     s.phase=0;
     if(!talk)look=d.yaw(1.4f);
   }
   s.facing+=clamp(remainder(atan2(look.x,look.z)-s.facing,2*pi),-dt*5,dt*5);
 }
}
