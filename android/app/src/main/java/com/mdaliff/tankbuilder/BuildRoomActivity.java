package com.mdaliff.tankbuilder;

import android.app.Activity;
import android.opengl.GLSurfaceView;
import android.os.Bundle;
import android.view.MotionEvent;
import android.view.Gravity;
import android.graphics.Color;
import android.widget.*;
import android.view.View;
import org.json.*;
import java.io.*;

import javax.microedition.khronos.egl.EGLConfig;
import javax.microedition.khronos.opengles.GL10;

public final class BuildRoomActivity extends Activity {
 private BuilderView canvas;
 private TextView status;
 private String selectedId="small_frame";
 private final int[] downHit={0};
 private float downX,downY;
 private boolean dragged=false;
 private boolean hammerMode=false;
 private long lastHammerTap=0;
 private float lastHammerX=0,lastHammerY=0;
 private boolean multiTouch=false;
 private float lastAngle=0,lastDistance=0,lastMidX=0,lastMidY=0,rotationAccumulator=0;
 private volatile int selectedPartId=0;
 private volatile boolean moveQueued=false;
 private volatile float pendingMoveX=0,pendingMoveY=0;
 private final java.util.ArrayList<Runnable> pendingNative=new java.util.ArrayList<>();

 @Override public void onCreate(Bundle b){
  super.onCreate(b);
  LinearLayout root=new LinearLayout(this); root.setOrientation(LinearLayout.HORIZONTAL); root.setBackgroundColor(Color.rgb(30,77,116));
  ScrollView scroll=new ScrollView(this); LinearLayout catalogue=new LinearLayout(this); catalogue.setOrientation(LinearLayout.VERTICAL); catalogue.setPadding(8,8,8,8); catalogue.setBackgroundColor(Color.rgb(42,64,82));
  TextView head=new TextView(this); head.setText("PART CATALOGUE"); head.setTextColor(Color.WHITE); head.setTextSize(16); head.setPadding(8,10,8,12); catalogue.addView(head);
  loadCatalogue(catalogue);
  scroll.addView(catalogue); root.addView(scroll,new LinearLayout.LayoutParams(dp(184),-1));
  LinearLayout work=new LinearLayout(this); work.setOrientation(LinearLayout.VERTICAL);
  LinearLayout bar=new LinearLayout(this); bar.setGravity(Gravity.CENTER_VERTICAL); bar.setPadding(6,4,6,4);
  Button test=new Button(this); test.setText("TEST ARENA"); test.setOnClickListener(v->startActivity(new android.content.Intent(this,TestArenaActivity.class)));
  Button hammer=new Button(this); hammer.setText("HAMMER"); hammer.setOnClickListener(v->{hammerMode=!hammerMode;hammer.setText(hammerMode?"HAMMER ON":"HAMMER");status.setText(hammerMode?"Hammer: tap joint once to lock; double-tap to loosen.":"Hammer tool off.");});
  TextView itemLabel=new TextView(this);itemLabel.setText("ITEM");itemLabel.setTextColor(Color.WHITE);itemLabel.setGravity(Gravity.CENTER);itemLabel.setTextSize(11);
  Button itemLeft=new Button(this);itemLeft.setText("<");itemLeft.setTextSize(17);itemLeft.setMinWidth(0);itemLeft.setPadding(0,0,0,0);itemLeft.setOnClickListener(v->{int id=selectedPartId;if(id!=0)canvas.queueEvent(()->NativeBuilder.rotate(id,-5));});
  Button itemRight=new Button(this);itemRight.setText(">");itemRight.setTextSize(17);itemRight.setMinWidth(0);itemRight.setPadding(0,0,0,0);itemRight.setOnClickListener(v->{int id=selectedPartId;if(id!=0)canvas.queueEvent(()->NativeBuilder.rotate(id,5));});
  Button remove=new Button(this); remove.setText("REMOVE"); remove.setOnClickListener(v->{int id=selectedPartId;if(id!=0)canvas.queueEvent(()->{NativeBuilder.remove(id);if(selectedPartId==id)selectedPartId=0;});});
  bar.addView(test);bar.addView(hammer);bar.addView(itemLabel);bar.addView(itemLeft,new LinearLayout.LayoutParams(dp(40),dp(46)));bar.addView(itemRight,new LinearLayout.LayoutParams(dp(40),dp(46)));bar.addView(remove);work.addView(bar,new LinearLayout.LayoutParams(-1,dp(52)));
  canvas=new BuilderView(); for(Runnable task:pendingNative)canvas.queueEvent(task); pendingNative.clear(); work.addView(canvas,new LinearLayout.LayoutParams(-1,0,1));
  status=new TextView(this);status.setTextColor(Color.WHITE);status.setText("Tap a part to select. Two-finger twist or ITEM < > rotates the selected part by 5°. HAMMER: tap the gold joint.");status.setPadding(10,8,10,8);work.addView(status);
  root.addView(work,new LinearLayout.LayoutParams(0,-1,1));setContentView(root);
 }
 private int dp(int n){return (int)(n*getResources().getDisplayMetrics().density+.5f);}
 private void loadCatalogue(LinearLayout list){
  try{
   InputStream in=getAssets().open("part_catalogue.json");ByteArrayOutputStream out=new ByteArrayOutputStream();byte[] buf=new byte[4096];int n;while((n=in.read(buf))>0)out.write(buf,0,n);
   JSONObject root=new JSONObject(new String(out.toByteArray(),"UTF-8"));JSONArray cats=root.getJSONArray("categories");
   for(int c=0;c<cats.length();c++){JSONObject cat=cats.getJSONObject(c);TextView label=new TextView(this);label.setText(cat.getString("title").toUpperCase());label.setTextColor(0xFF75C8FF);label.setPadding(8,14,4,5);list.addView(label);
    JSONArray items=cat.getJSONArray("items");
    for(int i=0;i<items.length();i++){JSONObject p=items.getJSONObject(i);String id=p.getString("id"),name=p.getString("name");int w=p.getInt("gridWidth"),h=p.getInt("gridHeight");float mass=(float)p.getDouble("mass");
     Button item=new Button(this);item.setText(name+"\n"+describePart(id)+"  •  "+p.getString("rarity"));item.setTextSize(10);item.setAllCaps(false);item.setGravity(Gravity.CENTER_VERTICAL|Gravity.LEFT);item.setOnClickListener(v->{selectedId=id;status.setText("Selected: "+name+" | tap canvas to place");});
     list.addView(item,new LinearLayout.LayoutParams(-1,dp(54)));
     canvasRegisterLater(id,w,h,mass);
    }
   }
  }catch(Exception e){TextView err=new TextView(this);err.setText("Catalogue load error: "+e.getMessage());err.setTextColor(Color.RED);list.addView(err);}
 }
 private String describePart(String id){
  if(id.contains("frame"))return "Open support structure for joining modules";
  if(id.contains("hull"))return "Main protective body shell";
  if(id.contains("track"))return "Continuous tread belt for rolling movement";
  if(id.contains("wheel")||id.contains("sprocket"))return "Round rolling or drive component";
  if(id.contains("spring"))return "Flexible suspension spring";
  if(id.contains("shock_absorber"))return "Suspension damper";
  if(id.contains("stabilizer"))return "Helps keep the build steady";
  if(id.contains("armour")||id.contains("armor")||id.contains("plate"))return "Protective outer panel";
  if(id.contains("shield")||id.contains("dome"))return "Protective curved module";
  if(id.contains("bumper")||id.contains("corner_guard"))return "Edge and corner protection";
  if(id.contains("engine"))return "Power unit with cooling fins";
  if(id.contains("motor"))return "Electric rotation motor";
  if(id.contains("battery")||id.contains("energy_cell"))return "Stored electrical power";
  if(id.contains("generator")||id.contains("power_core"))return "Produces or distributes energy";
  if(id.contains("fuel_tank"))return "Fuel storage module";
  if(id.contains("cooling_fan")||id.contains("cooling_system"))return "Airflow and heat control";
  if(id.contains("radar"))return "Rotating scan display";
  if(id.contains("scanner"))return "Detection and scan module";
  if(id.contains("antenna"))return "Signal mast";
  if(id.contains("repair"))return "Maintenance support module";
  if(id.contains("speed_booster"))return "Movement assist module";
  if(id.contains("jump_module"))return "Spring-assisted lift module";
  if(id.contains("drone"))return "Small animated utility unit";
  if(id.contains("magnetic"))return "Magnetic collection module";
  if(id.contains("collector"))return "Energy collection panel";
  if(id.contains("balancer"))return "Balance and alignment module";
  if(id.contains("stealth"))return "Low-profile utility shell";
  if(id.contains("headlights")||id.contains("searchlights")||id.contains("warning_lights")||id.contains("neon"))return "Lighting and visibility part";
  if(id.contains("flag"))return "Decorative flag on a pole";
  if(id.contains("exhaust")||id.contains("smoke"))return "Animated exhaust decoration";
  if(id.contains("spoiler"))return "Rear stabilizing fin";
  if(id.contains("spikes"))return "Decorative raised trim";
  if(id.contains("number_plate"))return "Identification plate";
  if(id.contains("emblem"))return "Decorative badge";
  if(id.contains("paint"))return "Surface pattern panel";
  if(id.contains("pivot"))return "General-purpose rotating connector";
  return "Decorative utility component";
 }
 private void canvasRegisterLater(String id,int w,int h,float m){Runnable task=()->NativeBuilder.registerPart(id,w,h,m);if(canvas!=null)canvas.queueEvent(task);else pendingNative.add(task);}
 @Override protected void onPause(){super.onPause();if(canvas!=null)canvas.onPause();}
 @Override protected void onResume(){super.onResume();if(canvas!=null)canvas.onResume();}

 private final class BuilderView extends GLSurfaceView {
  BuilderView(){super(BuildRoomActivity.this);setEGLContextClientVersion(2);setRenderer(new R());setRenderMode(GLSurfaceView.RENDERMODE_CONTINUOUSLY);}
  private float angle(MotionEvent e){float dx=e.getX(1)-e.getX(0),dy=e.getY(1)-e.getY(0);return (float)Math.atan2(dy,dx);}
  private float distance(MotionEvent e){float dx=e.getX(1)-e.getX(0),dy=e.getY(1)-e.getY(0);return (float)Math.sqrt(dx*dx+dy*dy);}
  private float midX(MotionEvent e){return (e.getX(0)+e.getX(1))*.5f;}
  private float midY(MotionEvent e){return (e.getY(0)+e.getY(1))*.5f;}
  @Override public boolean onTouchEvent(MotionEvent e){
   int action=e.getActionMasked();
   if(action==MotionEvent.ACTION_DOWN){downX=e.getX();downY=e.getY();dragged=false;multiTouch=false;downHit[0]=0;final float tx=downX,ty=downY;queueEvent(()->{int hit=NativeBuilder.hitTest(tx,ty);if(hit!=0)selectedPartId=hit;});return true;}
   if(action==MotionEvent.ACTION_POINTER_DOWN&&e.getPointerCount()>=2){
    multiTouch=true;lastAngle=angle(e);lastDistance=Math.max(1,distance(e));lastMidX=midX(e);lastMidY=midY(e);return true;
   }
   if(action==MotionEvent.ACTION_MOVE){
    if(multiTouch&&e.getPointerCount()>=2){
     float a=angle(e),d=Math.max(1,distance(e)),mx=midX(e),my=midY(e);
     float delta=a-lastAngle;while(delta>Math.PI)delta-=2*(float)Math.PI;while(delta< -Math.PI)delta+=2*(float)Math.PI;
     final float rotationDelta=delta;
     final float dx=mx-lastMidX,dy=my-lastMidY,factor=d/lastDistance;
     final int selected=selectedPartId;
     queueEvent(()->{
      NativeBuilder.gestureTransform(dx,dy,factor);
      if(selected!=0){rotationAccumulator+=(float)Math.toDegrees(rotationDelta);while(rotationAccumulator>=1.0f){NativeBuilder.rotate(selected,1);rotationAccumulator-=1.0f;}while(rotationAccumulator<=-1.0f){NativeBuilder.rotate(selected,-1);rotationAccumulator+=1.0f;}}
     });
     lastAngle=a;lastDistance=d;lastMidX=mx;lastMidY=my;return true;
    }
    float x=e.getX(),y=e.getY();
    if(Math.abs(x-downX)+Math.abs(y-downY)>dp(5))dragged=true;
    if(dragged){
     pendingMoveX=x;pendingMoveY=y;
     if(!moveQueued){
      moveQueued=true;
      final float sx0=downX,sy0=downY;
      queueEvent(()->{
       try{
        float tx=pendingMoveX,ty=pendingMoveY;
        int hit=downHit[0];if(hit==0)hit=NativeBuilder.hitTest(sx0,sy0);
        if(hit==0){int[] origin=NativeBuilder.screenToGrid(sx0,sy0);hit=NativeBuilder.place(selectedId,origin[0],origin[1]);}
        if(hit!=0){downHit[0]=hit;selectedPartId=hit;int[] target=NativeBuilder.screenToGrid(tx,ty);NativeBuilder.move(hit,target[0],target[1]);}
       }finally{moveQueued=false;}
      });
     }
    }
    return true;
   }
   if(action==MotionEvent.ACTION_POINTER_UP){multiTouch=true;return true;}
   if(action==MotionEvent.ACTION_UP){
    if(multiTouch){multiTouch=false;rotationAccumulator=0;return true;}
    final float x=e.getX(),y=e.getY(),startX=downX,startY=downY;final boolean moved=dragged;final String partToPlace=selectedId;final boolean useHammer=hammerMode;
    queueEvent(()->{
     if(useHammer&&!moved){long now=android.os.SystemClock.uptimeMillis();boolean doubleTap=now-lastHammerTap<450&&Math.abs(x-lastHammerX)+Math.abs(y-lastHammerY)<dp(24);boolean strong=!doubleTap;boolean changed=NativeBuilder.setJointState(x,y,strong);if(changed){lastHammerTap=doubleTap?0:now;lastHammerX=x;lastHammerY=y;status.post(()->status.setText(strong?"Joint locked. Double-tap this joint to loosen.":"Joint loosened; connector will wobble."));return;}}
     int hit=downHit[0];if(hit==0)hit=NativeBuilder.hitTest(startX,startY);
     int[] cell=NativeBuilder.screenToGrid(x,y);
     if(hit!=0){if(moved){int[] target=NativeBuilder.screenToGrid(x,y);NativeBuilder.move(hit,target[0],target[1]);}else selectedPartId=hit;}
     else if(!moved){int id=NativeBuilder.place(partToPlace,cell[0],cell[1]);if(id!=0)selectedPartId=id;}
     String raw=NativeBuilder.stats();int count=0;try{count=new org.json.JSONArray(NativeBuilder.snapshot()).length();}catch(Exception ignored){}final String info="BUILD  •  Parts: "+count+"  •  "+raw.replaceAll("[{}\"\\\\]","");status.post(()->status.setText(info+"  |  drag to move; two-finger twist to rotate"));
    });return true;
   }
   return true;
  }
 } 
 private static final class R implements GLSurfaceView.Renderer {
  public void onSurfaceCreated(GL10 gl,EGLConfig c){NativeBuilder.surfaceCreated();}
  public void onSurfaceChanged(GL10 gl,int w,int h){NativeBuilder.surfaceChanged(w,h);}
  public void onDrawFrame(GL10 gl){NativeBuilder.render();}
 }
}
