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
 private boolean multiTouch=false;
 private float lastAngle=0,lastDistance=0,lastMidX=0,lastMidY=0,rotationAccumulator=0;
 private volatile int selectedPartId=0;
 private final java.util.ArrayList<Runnable> pendingNative=new java.util.ArrayList<>();

 @Override public void onCreate(Bundle b){
  super.onCreate(b);
  LinearLayout root=new LinearLayout(this); root.setOrientation(LinearLayout.HORIZONTAL); root.setBackgroundColor(Color.rgb(12,19,28));
  ScrollView scroll=new ScrollView(this); LinearLayout catalogue=new LinearLayout(this); catalogue.setOrientation(LinearLayout.VERTICAL); catalogue.setPadding(8,8,8,8); catalogue.setBackgroundColor(Color.rgb(20,31,44));
  TextView head=new TextView(this); head.setText("PART CATALOGUE"); head.setTextColor(Color.WHITE); head.setTextSize(16); head.setPadding(8,10,8,12); catalogue.addView(head);
  loadCatalogue(catalogue);
  scroll.addView(catalogue); root.addView(scroll,new LinearLayout.LayoutParams(dp(184),-1));
  LinearLayout work=new LinearLayout(this); work.setOrientation(LinearLayout.VERTICAL);
  LinearLayout bar=new LinearLayout(this); bar.setGravity(Gravity.CENTER_VERTICAL); bar.setPadding(6,4,6,4);
  Button rotate=new Button(this); rotate.setText("ROTATE 90°"); rotate.setOnClickListener(v->{int id=selectedPartId;if(id!=0)canvas.queueEvent(()->NativeBuilder.rotate(id,1));});
  Button remove=new Button(this); remove.setText("REMOVE"); remove.setOnClickListener(v->{int id=selectedPartId;if(id!=0)canvas.queueEvent(()->{NativeBuilder.remove(id);if(selectedPartId==id)selectedPartId=0;});});
  bar.addView(rotate);bar.addView(remove);work.addView(bar,new LinearLayout.LayoutParams(-1,dp(52)));
  canvas=new BuilderView(); for(Runnable task:pendingNative)canvas.queueEvent(task); pendingNative.clear(); work.addView(canvas,new LinearLayout.LayoutParams(-1,0,1));
  status=new TextView(this);status.setTextColor(Color.WHITE);status.setText("Select a part, tap to place, drag to move. Two fingers: twist to rotate, pinch to zoom, move to pan.");status.setPadding(10,8,10,8);work.addView(status);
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
     Button item=new Button(this);item.setText(name+"  •  "+p.getString("rarity"));item.setTextSize(10);item.setAllCaps(false);item.setOnClickListener(v->{selectedId=id;status.setText("Selected: "+name+" | tap canvas to place");});
     list.addView(item,new LinearLayout.LayoutParams(-1,dp(42)));
     canvasRegisterLater(id,w,h,mass);
    }
   }
  }catch(Exception e){TextView err=new TextView(this);err.setText("Catalogue load error: "+e.getMessage());err.setTextColor(Color.RED);list.addView(err);}
 }
 private void canvasRegisterLater(String id,int w,int h,float m){Runnable task=()->NativeBuilder.registerPart(id,w,h,m);if(canvas!=null)canvas.queueEvent(task);else pendingNative.add(task);}
 @Override protected void onPause(){super.onPause();if(canvas!=null)canvas.onPause();}
 @Override protected void onResume(){super.onResume();if(canvas!=null)canvas.onResume();}

 private final class BuilderView extends GLSurfaceView {
  BuilderView(){super(BuildRoomActivity.this);setEGLContextClientVersion(2);setRenderer(new R());setRenderMode(GLSurfaceView.RENDERMODE_CONTINUOUSLY);}
  @Override public boolean onTouchEvent(MotionEvent e){
   int action=e.getActionMasked();
   if(action==MotionEvent.ACTION_DOWN){downX=e.getX();downY=e.getY();dragged=false;multiTouch=false;return true;}
   if(action==MotionEvent.ACTION_POINTER_DOWN && e.getPointerCount()>=2){
    multiTouch=true;rotationAccumulator=0;lastAngle=(float)Math.atan2(e.getY(1)-e.getY(0),e.getX(1)-e.getX(0));
    float dx=e.getX(1)-e.getX(0),dy=e.getY(1)-e.getY(0);lastDistance=(float)Math.sqrt(dx*dx+dy*dy);
    lastMidX=(e.getX(0)+e.getX(1))*.5f;lastMidY=(e.getY(0)+e.getY(1))*.5f;return true;
   }
   if(action==MotionEvent.ACTION_MOVE){
    if(multiTouch&&e.getPointerCount()>=2){
     float dx=e.getX(1)-e.getX(0),dy=e.getY(1)-e.getY(0);
     float dist=(float)Math.sqrt(dx*dx+dy*dy),angle=(float)Math.atan2(dy,dx);
     float midX=(e.getX(0)+e.getX(1))*.5f,midY=(e.getY(0)+e.getY(1))*.5f;
     float twist=angle-lastAngle;while(twist>(float)Math.PI)twist-=(float)(2*Math.PI);while(twist<-(float)Math.PI)twist+=(float)(2*Math.PI);
     rotationAccumulator+=twist;
     final int turns=(int)(rotationAccumulator/((float)Math.PI/4.0f));
     if(turns!=0){rotationAccumulator-=turns*((float)Math.PI/4.0f);final int target=selectedPartId;if(target!=0)queueEvent(()->NativeBuilder.rotate(target,turns));}
     final float panDx=midX-lastMidX,panDy=midY-lastMidY;
     final float zoomFactor=lastDistance>1.0f?dist/lastDistance:1.0f;
     queueEvent(()->NativeBuilder.gestureTransform(panDx,panDy,zoomFactor));
     lastAngle=angle;lastDistance=dist;lastMidX=midX;lastMidY=midY;return true;
    }
    if(!multiTouch&&Math.abs(e.getX()-downX)+Math.abs(e.getY()-downY)>dp(8))dragged=true;
    return true;
   }
   if(action==MotionEvent.ACTION_POINTER_UP){multiTouch=true;return true;}
   if(action==MotionEvent.ACTION_UP){
    if(multiTouch){multiTouch=false;return true;}
    final float x=e.getX(),y=e.getY(),startX=downX,startY=downY;final boolean moved=dragged;final String partToPlace=selectedId;
    queueEvent(()->{
     int hit=NativeBuilder.hitTest(startX,startY);
     int[] cell=NativeBuilder.screenToGrid(x,y);
     if(hit!=0){if(moved)NativeBuilder.move(hit,cell[0],cell[1]);downHit[0]=hit;selectedPartId=hit;}
     else if(!moved){int id=NativeBuilder.place(partToPlace,cell[0],cell[1]);if(id!=0){downHit[0]=id;selectedPartId=id;}}
     String info=NativeBuilder.stats();status.post(()->status.setText(info+"  |  two-finger twist/pinch enabled"));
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
