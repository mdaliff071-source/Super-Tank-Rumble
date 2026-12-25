package com.mdaliff.tankbuilder;

import android.app.Activity;
import android.os.Bundle;
import android.content.SharedPreferences;
import android.graphics.*;
import android.view.*;
import android.widget.*;
import org.json.*;
import java.io.*;
import java.util.HashSet;

public final class TestArenaActivity extends Activity {
 private SharedPreferences prefs; private TextView info; private ArenaStage stage;
 private String[] names,ids; private JSONArray builtParts=new JSONArray(), builtJoints=new JSONArray(); private static final String[] KEYS={"A","B","C","D","<",">"};

 private JSONArray connectedAssembly(JSONArray parts,JSONArray joints){
  if(parts==null||parts.length()==0)return new JSONArray();
  java.util.HashMap<Integer,java.util.HashSet<Integer>> graph=new java.util.HashMap<>();
  for(int i=0;i<parts.length();i++){JSONObject p=parts.optJSONObject(i);if(p!=null)graph.put(p.optInt("instance"),new java.util.HashSet<Integer>());}
  for(int i=0;i<joints.length();i++){JSONObject j=joints.optJSONObject(i);if(j==null)continue;int a=j.optInt("a"),b=j.optInt("b");if(graph.containsKey(a)&&graph.containsKey(b)){graph.get(a).add(b);graph.get(b).add(a);}}
  java.util.HashSet<Integer> visited=new java.util.HashSet<>(),largest=new java.util.HashSet<>();
  for(Integer start:graph.keySet()){if(visited.contains(start))continue;java.util.HashSet<Integer> group=new java.util.HashSet<>();java.util.ArrayDeque<Integer> queue=new java.util.ArrayDeque<>();queue.add(start);while(!queue.isEmpty()){int id=queue.removeFirst();if(!visited.add(id))continue;group.add(id);for(Integer next:graph.get(id))if(!visited.contains(next))queue.addLast(next);}if(group.size()>largest.size())largest=group;}
  JSONArray connected=new JSONArray();for(int i=0;i<parts.length();i++){JSONObject p=parts.optJSONObject(i);if(p!=null&&largest.contains(p.optInt("instance")))connected.put(p);}
  return connected;
 }

 private int dp(int n){return (int)(n*getResources().getDisplayMetrics().density+.5f);}
 private Button btn(String s){Button b=new Button(this);b.setText(s);b.setAllCaps(false);return b;}
 public void onCreate(Bundle b){super.onCreate(b);setRequestedOrientation(0);prefs=getSharedPreferences("arena_controls",0);loadItems();try{JSONObject snap=new JSONObject(NativeBuilder.snapshot());builtParts=snap.optJSONArray("parts");builtJoints=snap.optJSONArray("joints");if(builtParts==null)builtParts=new JSONArray();if(builtJoints==null)builtJoints=new JSONArray();builtParts=connectedAssembly(builtParts,builtJoints);}catch(Exception ignored){}
  FrameLayout root=new FrameLayout(this);stage=new ArenaStage(this);root.addView(stage,new FrameLayout.LayoutParams(-1,-1));
  LinearLayout top=new LinearLayout(this);top.setGravity(Gravity.CENTER_VERTICAL);top.setPadding(dp(8),0,dp(8),0);
  TextView title=new TextView(this);title.setText("TEST ARENA");title.setTextColor(-1);title.setTextSize(18);top.addView(title,new LinearLayout.LayoutParams(0,dp(52),1));
  Button custom=btn("CUSTOM ROOM");custom.setOnClickListener(v->customRoom());top.addView(custom);Button back=btn("BUILD ROOM");back.setOnClickListener(v->finish());top.addView(back);
  root.addView(top,new FrameLayout.LayoutParams(-1,dp(56),Gravity.TOP));
  info=new TextView(this);info.setText("Test platform • Connect utility parts in CUSTOM ROOM");info.setTextColor(-1);info.setGravity(Gravity.CENTER);info.setShadowLayer(3,1,1,Color.BLACK);FrameLayout.LayoutParams inf=new FrameLayout.LayoutParams(-1,dp(40),Gravity.TOP);inf.topMargin=dp(58);root.addView(info,inf);
  LinearLayout bottom=new LinearLayout(this);bottom.setPadding(dp(8),dp(4),dp(8),dp(6));bottom.setGravity(Gravity.CENTER_VERTICAL);
  LinearLayout abcd=new LinearLayout(this);for(String k:new String[]{"A","B","C","D"}){Button x=btn(k);x.setTextSize(19);x.setOnClickListener(v->press(k));abcd.addView(x,new LinearLayout.LayoutParams(dp(52),dp(54)));}bottom.addView(abcd,new LinearLayout.LayoutParams(0,-2,1));
  TextView wl=new TextView(this);wl.setText("DRIVE ");wl.setTextColor(-1);bottom.addView(wl);
  Button l=btn("<");l.setTextSize(22);l.setOnTouchListener((v,e)->{if(e.getAction()==MotionEvent.ACTION_DOWN){stage.drive(-1);return true;}if(e.getAction()==MotionEvent.ACTION_UP||e.getAction()==MotionEvent.ACTION_CANCEL){stage.drive(0);return true;}return true;});bottom.addView(l,new LinearLayout.LayoutParams(dp(58),dp(58)));
  Button r=btn(">");r.setTextSize(22);r.setOnTouchListener((v,e)->{if(e.getAction()==MotionEvent.ACTION_DOWN){stage.drive(1);return true;}if(e.getAction()==MotionEvent.ACTION_UP||e.getAction()==MotionEvent.ACTION_CANCEL){stage.drive(0);return true;}return true;});bottom.addView(r,new LinearLayout.LayoutParams(dp(58),dp(58)));
  root.addView(bottom,new FrameLayout.LayoutParams(-1,dp(72),Gravity.BOTTOM));setContentView(root);
 }
 private void loadItems(){try{
  InputStream in=getAssets().open("part_catalogue.json");ByteArrayOutputStream o=new ByteArrayOutputStream();byte[] b=new byte[4096];int n;while((n=in.read(b))>0)o.write(b,0,n);
  JSONArray cats=new JSONObject(new String(o.toByteArray(),"UTF-8")).getJSONArray("categories");
  java.util.ArrayList<String> ns=new java.util.ArrayList<>(),is=new java.util.ArrayList<>();ns.add("Not connected");is.add("");
  for(int c=0;c<cats.length();c++){JSONObject cat=cats.getJSONObject(c);String category=cat.optString("id","");
   if(category.equals("weapons")||category.equals("cannons"))continue;
   JSONArray a=cat.getJSONArray("items");for(int j=0;j<a.length();j++){JSONObject p=a.getJSONObject(j);ns.add(p.getString("name"));is.add(p.getString("id"));}
  }
  names=ns.toArray(new String[0]);ids=is.toArray(new String[0]);
 }catch(Exception e){names=new String[]{"Not connected"};ids=new String[]{""};}}
 private void press(String k){String id=prefs.getString(k,""),name=prefs.getString(k+"_name","");
  if(id.isEmpty()){info.setText(k+" not connected • CUSTOM ROOM kholo");return;}
  stage.toggle(k,name);info.setText(k+" → "+name+" • module "+(stage.isActive(k)?"ON":"OFF"));
 }
 private void drive(int direction){stage.drive(direction);info.setText(direction<0?"Moving left":"Moving right");}
 private void customRoom(){LinearLayout box=new LinearLayout(this);box.setPadding(dp(12),dp(8),dp(12),dp(8));box.setOrientation(1);
  TextView h=new TextView(this);h.setText("CUSTOM ROOM — connect utility parts to A/B/C/D");h.setTextSize(17);box.addView(h);Spinner[] ss=new Spinner[4];
  for(int i=0;i<4;i++){String key=KEYS[i];LinearLayout row=new LinearLayout(this);TextView label=new TextView(this);label.setText(key+"  →  ");row.addView(label,new LinearLayout.LayoutParams(dp(48),-2));
   Spinner s=new Spinner(this);ArrayAdapter<String> ad=new ArrayAdapter<>(this,android.R.layout.simple_spinner_item,names);ad.setDropDownViewResource(android.R.layout.simple_spinner_dropdown_item);s.setAdapter(ad);
   int selected=0;String old=prefs.getString(key,"");for(int j=0;j<ids.length;j++)if(ids[j].equals(old)){selected=j;break;}s.setSelection(selected);row.addView(s,new LinearLayout.LayoutParams(0,dp(46),1));box.addView(row);ss[i]=s;
  }
  new android.app.AlertDialog.Builder(this).setView(box).setPositiveButton("SAVE",(d,w)->{SharedPreferences.Editor e=prefs.edit();for(int i=0;i<4;i++){int j=ss[i].getSelectedItemPosition();e.putString(KEYS[i],ids[j]);e.putString(KEYS[i]+"_name",names[j]);}e.apply();stage.clearControls();info.setText("Saved! Tap A/B/C/D to test connected modules.");}).setNegativeButton("CANCEL",null).show();
 }
 private final class ArenaStage extends View{
  private final Paint p=new Paint(3);private final HashSet<String> active=new HashSet<>();private final java.util.HashMap<String,String> labels=new java.util.HashMap<>();private float vehicleX,vehicleY,velocityX,velocityY,wheelSpin,engineTime,trackPhase=0f,accumulator=0f;private int driveInput=0;private long lastTick=System.nanoTime();private final java.util.ArrayList<Smoke> smoke=new java.util.ArrayList<>();private float density;
  ArenaStage(android.content.Context c){super(c);density=getResources().getDisplayMetrics().density;post(tick);}
  private final Runnable tick=new Runnable(){public void run(){long now=System.nanoTime();float elapsed=Math.min(.05f,(now-lastTick)/1e9f);lastTick=now;accumulator+=elapsed;int steps=0;while(accumulator>=1f/60f&&steps<3){step(1f/60f);accumulator-=1f/60f;steps++;}if(steps==3)accumulator=0f;postInvalidateOnAnimation();postDelayed(this,16);}};
  private final class Smoke{float x,y,vx,vy,life;Smoke(float a,float b){x=a;y=b;vx=-dp(12);vy=-dp(22);life=1;}}
  private float suspensionCompression=0f,suspensionVelocity=0f,chassisAngle=0f,angularVelocity=0f;
  private float chassisMass=1f,bodyInertia=1f,bodyAngularVelocity=0f,baseY=0f;private boolean spawned=false;private int groundedWheels=0,totalWheels=0;
  private float[] wheelSpring=new float[32],wheelSpringVelocity=new float[32];
  private void step(float dt){
   if(builtParts.length()==0)return;
   dt=Math.min(dt,1f/60f);engineTime+=dt;
   final float ground=getHeight()*.80f;
   final float scale=Math.min((getWidth()-dp(80))/(12f*48f),(getHeight()*.52f)/(8f*48f));
   final float pivotX=12f*48f*.5f,pivotY=8f*48f*.5f;
   if(!spawned){float bottom=-Float.MAX_VALUE;for(int si=0;si<builtParts.length();si++){JSONObject q=builtParts.optJSONObject(si);if(q==null)continue;float x=(float)q.optDouble("x",0),y=(float)q.optDouble("y",0),pw=(float)q.optDouble("w",0),ph=(float)q.optDouble("h",0),rot=(float)Math.toRadians(q.optDouble("rotation",0));float cr=(float)Math.cos(rot),sr=(float)Math.sin(rot),pcx=x+pw*.5f,pcy=y+ph*.5f;if("circle".equals(q.optString("shape",""))){float cy0=pivotY+(pcx-pivotX)*sr+(pcy-pivotY)*cr+Math.min(pw,ph)*.46f;bottom=Math.max(bottom,cy0);}else{float[] xx={-pw*.5f,pw*.5f,pw*.5f,-pw*.5f},yy={-ph*.5f,-ph*.5f,ph*.5f,ph*.5f};for(int k=0;k<4;k++)bottom=Math.max(bottom,pivotY+(pcx-pivotX+xx[k])*sr+(pcy-pivotY+yy[k])*cr);}}if(bottom==-Float.MAX_VALUE)bottom=pivotY;baseY=ground-(bottom-pivotY)*scale;spawned=true;}
   float mass=0f,comX=0f,comY=0f;int wheels=0,tracks=0;
   for(int i=0;i<builtParts.length();i++){
    JSONObject q=builtParts.optJSONObject(i);if(q==null)continue;
    float x=(float)q.optDouble("x",0),y=(float)q.optDouble("y",0),pw=(float)q.optDouble("w",0),ph=(float)q.optDouble("h",0);
    float m=Math.max(.1f,(float)q.optDouble("mass",1));mass+=m;comX+=(x+pw*.5f)*m;comY+=(y+ph*.5f)*m;
    if("circle".equals(q.optString("shape","")))wheels++;else if(q.optString("id","").contains("track"))tracks++;
   }
   chassisMass=Math.max(.1f,mass);comX/=chassisMass;comY/=chassisMass;
   float bodyW=0f,bodyH=0f;
   for(int i=0;i<builtParts.length();i++){JSONObject q=builtParts.optJSONObject(i);if(q!=null){bodyW=Math.max(bodyW,(float)q.optDouble("x",0)+(float)q.optDouble("w",0));bodyH=Math.max(bodyH,(float)q.optDouble("y",0)+(float)q.optDouble("h",0));}}
   bodyInertia=Math.max(1f,chassisMass*(bodyW*bodyW+bodyH*bodyH)*scale*scale/12f);
   velocityY+=dp(520)*dt;
   float angle=chassisAngle,ca=(float)Math.cos(angle),sa=(float)Math.sin(angle);
   float originX=getWidth()*.5f+vehicleX-pivotX*scale;
   float originY=baseY+vehicleY-pivotY*scale;
   float maxPolygonY=-Float.MAX_VALUE,trackBottom=-Float.MAX_VALUE,trackCenterX=0f,torque=0f,totalSupport=0f;int groundedWheels=0,groundedTracks=0;
   int wi=0;
   for(int i=0;i<builtParts.length();i++){
    JSONObject q=builtParts.optJSONObject(i);if(q==null)continue;
    float x=(float)q.optDouble("x",0),y=(float)q.optDouble("y",0),pw=(float)q.optDouble("w",0),ph=(float)q.optDouble("h",0);
    float rot=(float)Math.toRadians(q.optDouble("rotation",0))+angle;
    float cr=(float)Math.cos(rot),sr=(float)Math.sin(rot);
    float pcx=x+pw*.5f,pcy=y+ph*.5f;
    if("circle".equals(q.optString("shape",""))){
     if(wi>=wheelSpring.length)continue;
     float dx=pcx-pivotX,dy=pcy-pivotY;
     float wx=originX+(pivotX+dx*ca-dy*sa)*scale;
     float wy=originY+(pivotY+dx*sa+dy*ca)*scale;
     float radius=Math.min(pw,ph)*.46f*scale;
     float penetration=wy+radius-ground;
     float target=Math.max(0f,Math.min(dp(22),penetration));
     float k=18f/Math.max(1,wheels),damp=5.5f/Math.max(1,wheels);
     wheelSpringVelocity[wi]+=(target-wheelSpring[wi])*38f*dt;
     wheelSpringVelocity[wi]*=Math.max(0f,1f-8f*dt);
     wheelSpring[wi]+=wheelSpringVelocity[wi]*dt;
     wheelSpring[wi]=Math.max(0f,Math.min(dp(22),wheelSpring[wi]));
     if(penetration>0f){groundedWheels++;
      float supportAccel=k*wheelSpring[wi]+damp*Math.max(0f,velocityY);
      float support=supportAccel*chassisMass;
      totalSupport+=support;
      torque+=(wx-(getWidth()*.5f+vehicleX))*support*.00065f;
     }
     wi++;
    }else{
     float[] xs={-pw*.5f,pw*.5f,pw*.5f,-pw*.5f};
     float[] ys={-ph*.5f,-ph*.5f,ph*.5f,ph*.5f};float partBottom=-Float.MAX_VALUE;
     for(int k=0;k<4;k++){
      float wx=originX+(pivotX+(pcx-pivotX+xs[k])*cr-(pcy-pivotY+ys[k])*sr)*scale;
      float wy=originY+(pivotY+(pcx-pivotX+xs[k])*sr+(pcy-pivotY+ys[k])*cr)*scale;
      maxPolygonY=Math.max(maxPolygonY,wy);partBottom=Math.max(partBottom,wy);
     }
     if(q.optString("id","").contains("track")){trackBottom=Math.max(trackBottom,partBottom);trackCenterX=originX+(pivotX+(pcx-pivotX)*ca-(pcy-pivotY)*sa)*scale;}
    }
   }
   if(tracks>0&&trackBottom>=ground-dp(3)){groundedTracks=tracks;float trackSupport=chassisMass*dp(520);totalSupport+=trackSupport;torque+=(trackCenterX-(getWidth()*.5f+vehicleX))*trackSupport*.00065f;}
   this.totalWheels=wheels;this.groundedWheels=groundedWheels;
   velocityX+=driveInput*dp(105)/chassisMass*dt*((groundedWheels+groundedTracks)>0?1f:0f);
   velocityX*=Math.max(0f,1f-.8f*dt);
   if(totalSupport>0f)velocityY-=Math.min(dp(1100),totalSupport/chassisMass)*dt;
   float hullPen=maxPolygonY-ground;
   if(hullPen>0f){vehicleY-=Math.min(hullPen,dp(10));if(velocityY>0f)velocityY=0f;}
   float driveTorque=driveInput*chassisMass*dp(10)*((groundedWheels+groundedTracks)>0?1f:0f);
   bodyAngularVelocity+=(torque+driveTorque)/bodyInertia*dt;
   bodyAngularVelocity*=Math.max(0f,1f-3.2f*dt);
   chassisAngle+=bodyAngularVelocity*dt;
   vehicleX+=velocityX*dt;vehicleY+=velocityY*dt;
   vehicleX=Math.max(-getWidth()*.32f,Math.min(getWidth()*.32f,vehicleX));
   wheelSpin+=velocityX*dt/Math.max(1f,dp(34));trackPhase+=velocityX*dt*.42f;
   if(driveInput!=0&&smoke.size()<14&&Math.random()<.14)smoke.add(new Smoke(getWidth()*.5f+vehicleX-dp(30),baseY+vehicleY));
   for(int i=smoke.size()-1;i>=0;i--){Smoke z=smoke.get(i);z.x+=z.vx*dt;z.y+=z.vy*dt;z.life-=dt*.75f;if(z.life<=0)smoke.remove(i);}
  }
  boolean isActive(String k){return active.contains(k);}
  void toggle(String k,String name){if(active.contains(k))active.remove(k);else active.add(k);labels.put(k,name);invalidate();}
  void clearControls(){active.clear();labels.clear();invalidate();}
  void drive(int d){driveInput=d;invalidate();}
  private void fill(Canvas c,int color){p.setColor(color);p.setStyle(Paint.Style.FILL);}
  private void cloud(Canvas c,float x,float y){fill(c,0xfff8fdff);c.drawCircle(x,y,dp(17),p);c.drawCircle(x+dp(17),y-dp(7),dp(21),p);c.drawCircle(x+dp(38),y,dp(16),p);c.drawRoundRect(x-dp(3),y,x+dp(42),y+dp(13),dp(8),dp(8),p);}
  protected void onDraw(Canvas c){float w=getWidth(),h=getHeight();p.setShader(new LinearGradient(0,0,0,h,0xff58b5ef,0xffe0f5ff,Shader.TileMode.CLAMP));c.drawRect(0,0,w,h,p);p.setShader(null);
   cloud(c,w*.16f,h*.22f);cloud(c,w*.53f,h*.17f);cloud(c,w*.82f,h*.28f);
   fill(c,0xff79c96a);c.drawRect(0,h*.77f,w,h*.80f,p);fill(c,0xffb9c0c5);c.drawRect(0,h*.80f,w,h*.92f,p);fill(c,0xff777f86);c.drawRect(0,h*.92f,w,h,p);fill(c,0xffe4e8ea);p.setStrokeWidth(dp(3));c.drawLine(0,h*.80f,w,h*.80f,p);
   float cx=w*.5f+vehicleX,cy=(spawned?baseY:h*.67f)+vehicleY,scale=Math.min((w-dp(80))/(12f*48f),(h*.52f)/(8f*48f));
   if(builtParts.length()==0){fill(c,0xff526d78);p.setTextSize(dp(15));p.setTextAlign(Paint.Align.CENTER);c.drawText("No parts in Build Room yet",w*.5f,cy,p);}
   else{c.save();c.rotate((float)Math.toDegrees(chassisAngle),cx,cy);c.translate(cx-(12f*48f*scale)*.5f,cy-(8f*48f*scale)*.5f);c.scale(scale,scale);
    int wheelDrawIndex=0;
    for(int i=0;i<builtParts.length();i++){try{JSONObject part=builtParts.getJSONObject(i);float px=(float)part.getDouble("x"),py=(float)part.getDouble("y"),pw=(float)part.getDouble("w"),ph=(float)part.getDouble("h");float originalPy=py;String id=part.optString("id","part");int rot=part.optInt("rotation",0);boolean wheel=part.optString("shape","").equals("circle");if(wheel&&wheelDrawIndex<wheelSpring.length){py-=wheelSpring[wheelDrawIndex]/Math.max(.01f,scale)*.55f;wheelDrawIndex++;}c.save();c.rotate(rot,px+pw*.5f,py+ph*.5f);
      fill(c,0xff263640);
      int face=(id.contains("frame")?0xff587887:(wheel||id.contains("track")?0xff8c9a9d:(id.contains("armor")||id.contains("armour")?0xffc18a42:0xff738c95)));fill(c,face);if(id.contains("track")){float inset=Math.max(4f,ph*.12f);RectF belt=new RectF(px+inset,py+inset,px+pw-inset,py+ph-inset);float radius=Math.min((belt.bottom-belt.top)*.48f,(belt.right-belt.left)*.18f);Path beltPath=new Path();beltPath.addRoundRect(belt,radius,radius,Path.Direction.CW);p.setColor(0xff263238);p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(Math.max(5f,ph*.16f));c.drawPath(beltPath,p);p.setStyle(Paint.Style.FILL);PathMeasure measure=new PathMeasure(beltPath,false);float pathLength=measure.getLength();float linkStep=Math.max(9f,ph*.28f);float[] pos=new float[2],tan=new float[2];int links=Math.max(8,(int)(pathLength/linkStep));float phase=pathLength>0?((trackPhase*linkStep*1.8f)%pathLength):0f;for(int ti=0;ti<links;ti++){float d=(ti*pathLength/links+phase)%pathLength;if(measure.getPosTan(d,pos,tan)){float angle=(float)Math.toDegrees(Math.atan2(tan[1],tan[0]));c.save();c.rotate(angle,pos[0],pos[1]);p.setColor(0xffaab7ba);c.drawRoundRect(pos[0]-linkStep*.34f,pos[1]-Math.max(2f,ph*.055f),pos[0]+linkStep*.34f,pos[1]+Math.max(2f,ph*.055f),Math.max(2f,ph*.045f),Math.max(2f,ph*.045f),p);p.setColor(0xffe0e8e9);c.drawRect(pos[0]-linkStep*.12f,pos[1]-Math.max(1f,ph*.018f),pos[0]+linkStep*.12f,pos[1]+Math.max(1f,ph*.018f),p);c.restore();}}int rollers=Math.max(2,Math.min(6,(int)(pw/30f)));for(int ri=0;ri<rollers;ri++){float rx=px+pw*(.18f+ri*(.64f/Math.max(1,rollers-1)));float ry=py+ph*.5f;float rad=Math.min(ph*.22f,pw*.09f);p.setColor(0xff354a54);c.drawCircle(rx,ry,rad,p);p.setColor(0xffc4d0d2);p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(Math.max(2,rad*.16f));c.drawCircle(rx,ry,rad*.72f,p);p.setStyle(Paint.Style.FILL);c.save();c.rotate(trackPhase*57.3f,rx,ry);p.setColor(0xffe1e8e9);for(int spoke=0;spoke<6;spoke++){double aa=spoke*Math.PI/3;c.drawLine(rx,ry,rx+(float)Math.cos(aa)*rad*.62f,ry+(float)Math.sin(aa)*rad*.62f,p);}c.restore();p.setColor(0xff354a54);c.drawCircle(rx,ry,Math.max(2f,rad*.16f),p);}}
      else if(wheel){float rr=Math.min(pw,ph)*.46f;float wcx=px+pw*.5f,wcy=py+ph*.5f;float mountY=originalPy+ph*.12f;p.setColor(0xff344b55);p.setStrokeWidth(Math.max(3,ph*.075f));p.setStyle(Paint.Style.STROKE);c.drawLine(wcx,mountY,wcx,wcy-rr*.65f,p);p.setStyle(Paint.Style.FILL);p.setColor(0xffd3dfe1);float coilStep=Math.max(3,ph*.075f);for(int ci=0;ci<5;ci++){float yy=mountY+(wcy-rr*.65f-mountY)*(ci+.5f)/5f;float side=(ci%2==0?1:-1)*coilStep*1.25f;c.drawLine(wcx-side,yy-coilStep,wcx+side,yy+coilStep,p);}c.drawCircle(wcx,wcy,rr,p);p.setColor(0xffc3d0d2);p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(Math.max(2,rr*.13f));c.drawCircle(px+pw*.5f,py+ph*.5f,rr*.72f,p);p.setStyle(Paint.Style.FILL);c.save();c.rotate(wheelSpin*57.3f,px+pw*.5f,py+ph*.5f);for(int spoke=0;spoke<8;spoke++){double aa=spoke*Math.PI/4;c.drawLine(px+pw*.5f,py+ph*.5f,px+pw*.5f+(float)Math.cos(aa)*rr*.7f,py+ph*.5f+(float)Math.sin(aa)*rr*.7f,p);}c.restore();}else if(id.contains("frame")){p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(Math.max(5,Math.min(pw,ph)*.13f));c.drawRect(px+4,py+4,px+pw-4,py+ph-4,p);p.setStyle(Paint.Style.FILL);}else if(id.contains("engine")||id.contains("motor")||id.contains("generator")){p.setColor(0xff263b46);c.drawRoundRect(px+3,py+3,px+pw-3,py+ph-3,8,8,p);p.setColor(0xff718d98);c.drawRoundRect(px+7,py+7,px+pw-7,py+ph-7,6,6,p);float ex=px+pw*.5f,ey=py+ph*.5f,er=Math.min(pw,ph)*.25f;p.setColor(0xff26343b);c.drawCircle(ex,ey,er,p);p.setColor(0xff75d9df);for(int blade=0;blade<4;blade++){double aa=engineTime*5.5+blade*Math.PI*.5;c.drawLine(ex,ey,ex+(float)Math.cos(aa)*er*.82f,ey+(float)Math.sin(aa)*er*.82f,p);}p.setColor(0xffffc45c);c.drawCircle(ex,ey,Math.max(2,er*.16f),p);for(int fi=0;fi<4;fi++){float fx=px+pw*(.2f+fi*.2f);p.setColor(0xff334b55);c.drawRect(fx,py+ph*.18f,fx+3,py+ph*.82f,p);}}
      else{c.drawRoundRect(px+3,py+3,px+pw-3,py+ph-3,4,4,p);}
      fill(c,0xffe6ad4c);float[][] pts={{px+pw*.5f,py},{px+pw,py+ph*.5f},{px+pw*.5f,py+ph},{px,py+ph*.5f}};for(float[] q:pts)c.drawCircle(q[0],q[1],Math.max(2.5f,Math.min(pw,ph)*.055f),p);
      c.restore();}catch(Exception ignored){}}
    c.restore();}
   for(int si=0;si<smoke.size();si++){Smoke z=smoke.get(si);int alpha=(int)(Math.max(0f,Math.min(1f,z.life))*105f);p.setColor(Color.argb(alpha,225,235,240));p.setStyle(Paint.Style.FILL);float radius=dp(3)+(1f-z.life)*dp(5);c.drawCircle(z.x,z.y,radius,p);}
   p.setTextAlign(Paint.Align.LEFT);p.setTextSize(dp(11));p.setColor(0xb51a2932);p.setStyle(Paint.Style.FILL);c.drawRoundRect(dp(10),h*.28f,dp(260),h*.28f+dp(42),dp(8),dp(8),p);p.setColor(Color.WHITE);String contact=(groundedWheels+groundedTracks)>0?(groundedWheels>0?"WHEELS CONTACT":"TRACK CONTACT"):"AIR / HULL CONTACT";c.drawText("RIGID BODY  MASS "+String.format(java.util.Locale.US,"%.1f",chassisMass),dp(20),h*.28f+dp(17),p);float comp=0f;for(int si=0;si<wheelSpring.length;si++)comp=Math.max(comp,wheelSpring[si]);c.drawText(contact+"  SPRING "+(int)comp+"px",dp(20),h*.28f+dp(33),p);
   p.setTextAlign(Paint.Align.CENTER);
   if(!active.isEmpty()){p.setTextSize(dp(11));p.setColor(Color.WHITE);StringBuilder s=new StringBuilder("ACTIVE: ");for(String k:new String[]{"A","B","C","D"})if(active.contains(k))s.append(k).append(" ").append(labels.get(k)).append("   ");c.drawText(s.toString(),w*.5f,h*.90f,p);}
  }
 }
}
