async function scenario(ctx){
 const a=character(ctx,'Host'),b=character(ctx,'Guest2'),g=character(ctx,'Guest');
 const hp=x=>get(x,'HealthComponent');
 const c=call(g,'GetComponentByClass',StaticFindObject('/Script/FSD.ShieldLinkComponent'));
 if(host){
   call(hp(b),'SetComponentTickEnabled',false);
   teleport(g,{X:-750,Y:0,Z:110});teleport(a,{X:-250,Y:700,Z:110});teleport(b,{X:450,Y:180,Z:110});
   SetProperty(hp(b),'ArmorDamage',25);
 }
 await sync('posed');await wait(1400);
 const errors=[];
 if(role==='Guest'){
   const pc=ctx.peer.pc,use=get(g,'UseComponentNew');
   const look=(yaw,pitch=-2)=>call(pc,'SetControlRotation',{Pitch:pitch,Yaw:yaw,Roll:0});
   const show=(stage)=>guard(()=>{
     const hover=name(call(use,'GetHoveringUsable')), radius=get(c,'LongRangeAimRadius');
     const visible=call(pc,'LineOfSightTo',b,call(get(pc,'PlayerCameraManager'),'GetCameraLocation'),false);
     log('observe',{stage,hover,radius,visible,down:call(a,'IsDown'),a:pos(a),b:pos(b),shield:get(hp(b),'ArmorDamage')});
     return {hover,radius,visible};
   });
   look(180);await wait(700);
   if(show('behind').radius!==100)errors.push('behind');
   look(0);await wait(700);
   if(show('open').radius!==0)errors.push('open');
   let wall;
   try{
    guard(()=>{
     wall=spawn(ctx.peer,StaticFindObject('/Script/Engine.StaticMeshActor'),{X:-180,Y:100,Z:120});
     const mesh=get(wall,'StaticMeshComponent');
     call(mesh,'SetMobility',2);
     call(mesh,'SetStaticMesh',load('/Engine/BasicShapes/Cube.Cube','StaticMesh'));
     call(mesh,'SetCollisionProfileName','BlockAll',true);
     call(wall,'SetActorScale3D',{X:1,Y:6,Z:6});
    });
    await wait(800);
    const blocked=show('wall');
    if(blocked.visible||blocked.radius!==100||blocked.hover?.includes('ShieldBoost'))errors.push('wall');
   }catch(e){errors.push(String(e))}
   if(name(wall))call(wall,'K2_DestroyActor');
   await wait(800);if(show('clear').radius!==0)errors.push('clear');
   look(180);
 }
 await sync('wall');
 if(host){
   teleport(a,{X:-590,Y:0,Z:110});
   protect(a,false);call(hp(a),'Kill',g);
 }
 await sync('down');await wait(1500);
 if(role==='Guest'){
   const pc=ctx.peer.pc,use=get(g,'UseComponentNew');
   for(const pitch of [-32,-2,-32]){
      call(pc,'SetControlRotation',{Pitch:pitch,Yaw:0,Roll:0});
      await wait(850);
      guard(()=>{
       const hover=name(call(use,'GetHoveringUsable')),radius=get(c,'LongRangeAimRadius');
       log('rescue',{pitch,hover,radius,down:call(a,'IsDown'),a:pos(a),b:pos(b)});
       if(!call(a,'IsDown')||!hover||hover.includes('ShieldBoost')||radius!==100)errors.push('rescue'+pitch);
      });
   }
 }
 await sync('end');assert(!errors.length,'safety',errors);
}
