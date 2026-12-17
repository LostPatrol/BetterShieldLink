// Test setup only. The guest Pak owns selection. The driver never writes targeting fields.
async function scenario(ctx){
 const a=character(ctx,'Host'),b=character(ctx,'Guest2'),g=character(ctx,'Guest');
 const hp=x=>get(x,'HealthComponent');
 const c=call(g,'GetComponentByClass',StaticFindObject('/Script/FSD.ShieldLinkComponent'));
 const use=get(g,'UseComponentNew');
 const first=ctx.players.find(x=>name(x)!==name(g));
 log('ids',{a:name(a),b:name(b),g:name(g),first:name(first),radius:get(c,'LongRangeAimRadius')});
 if(host){
   for(const x of [a,b])call(hp(x),'SetComponentTickEnabled',false);
   teleport(g,{X:-750,Y:0,Z:110});
 }
 const checks=[];
 let pick;
 if(role==='Guest')signal('first',name(first)===name(a)?'a':'b');
 await sync('firstSent');
 pick=poll('first');
 let i=0;
 for(const [ay,as,by,bs,expected] of [
   [0,25,700,25,a],[0,0,700,25,a],[0,12,700,25,a],[180,25,700,25,null],[180,12,700,25,null],[180,0,700,25,a],
   [0,25,180,0,b],[0,12,180,0,b],[180,0,0,25,a],
   [0,0,180,0,first],[180,0,0,0,first],[0,25,700,25,a],
   [140,25,210,0,b],[140,12,210,0,b],[210,0,140,0,first],
   [180,12,340,0,null],[0,25,180,0,b],[180,0,0,0,first]]){
   i++;
   if(host)guard(()=>{
     teleport(a,{X:-250,Y:ay,Z:110});
     teleport(b,{X:450,Y:by,Z:110});
     for(const [x,s] of [[a,as],[b,bs]])SetProperty(hp(x),'ArmorDamage',get(hp(x),'MaxArmor')-s);
   });
   await sync('pos'+i);
   if(role==='Guest')call(ctx.peer.pc,'SetControlRotation',{Pitch:-2,Yaw:0,Roll:0});
   await wait(850);
   if(role==='Guest')guard(()=>{
     const hover=call(use,'GetHoveringUsable');
     const owner=name(hover)?name(call(hover,'GetOwner')):null;
     const radius=get(c,'LongRangeAimRadius');
     const shield=x=>get(hp(x),'MaxArmor')-get(hp(x),'ArmorDamage');
     const ok=owner===name(expected)&&shield(a)===as&&shield(b)===bs;
     log('sample',{i,ok,a:pos(a),b:pos(b),g:pos(g),as:shield(a),bs:shield(b),radius,t:name(get(c,'LongRangeTarget')),hover:name(hover),expected:name(expected)});
     if(!ok)checks.push(i);
   });
   await sync('done'+i);
 }
 if(role==='Guest'){
   await windowEvent({op:'screen',name:'prompt'});
   await windowEvent({op:'key',code:69,ms:230});
 }
 await sync('key');await wait(1300);
 guard(()=>{
   const boost=load('/Game/GameElements/KPI/Perks/STE_ShieldBoost.STE_ShieldBoost_C');
   const stacks=x=>call(get(x,'StatusEffectsComponent'),'GetStackAmount',boost,g);
   log('result',{a:get(hp(a),'MaxArmor'),b:get(hp(b),'MaxArmor'),sa:stacks(a),sb:stacks(b),ready:attempt(()=>call(load('/Game/GameElements/KPI/Perks/PERK_ShieldLink.PERK_ShieldLink','FloatPerkAsset'),'CanUseCharge',ctx.peer.pc))});
   if(host && (stacks(a)!==Number(pick==='a')||stacks(b)!==Number(pick==='b')))checks.push('stacks');
 });
 if(host)for(const x of [a,b])call(hp(x),'SetComponentTickEnabled',true);
 await wait(1000);
 guard(()=>{
   const after={a:get(hp(a),'MaxArmor'),b:get(hp(b),'MaxArmor'),radius:get(c,'LongRangeAimRadius'),stat:name(get(c,'LongRangeAimRadiusStat')),hover:name(call(use,'GetHoveringUsable'))};
   log('after',after);
   if(after.a!==(pick==='a'?75:25)||after.b!==(pick==='b'?75:25)||after.radius!==100||!after.stat)checks.push('restore');
 });
 await sync('end');
 assert(!checks.length,'mismatches',checks);
}
