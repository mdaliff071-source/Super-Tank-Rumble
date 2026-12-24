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
  Button rotate=new Button(this); rotate.setText("ROTATE 90°"); rotate.setOnClickListener(v->{canvas.queueEvent(()->{int id=downHit[0];if(id!=0)NativeBuilder.rotate(id,1);});});
  Button remove=new Button(this); remove.setText("REMOVE"); remove.setOnClickListener(v->canvas.queueEvent(()->{if(downHit[0]!=0){NativeBuilder.remove(downHit[0]);downHit[0]=0;}}));
  bar.addView(rotate);bar.addView(remove);work.addView(bar,new LinearLayout.LayoutParams(-1,dp(52)));
  canvas=new BuilderView(); for(Runnable task:pendingNative)canvas.queueEvent(task); pendingNative.clear(); work.addView(canvas,new LinearLayout.LayoutParams(-1,0,1));
  status=new TextView(this);status.setTextColor(Color.WHITE);status.setText("Tap a catalogue part, then tap the grid. Drag placed parts to move.");status.setPadding(10,8,10,8);work.addView(status);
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
   if(e.getAction()==MotionEvent.ACTION_DOWN){downX=e.getX();downY=e.getY();dragged=false;return true;}
   if(e.getAction()==MotionEvent.ACTION_MOVE){if(Math.abs(e.getX()-downX)+Math.abs(e.getY()-downY)>dp(8))dragged=true;return true;}
   if(e.getAction()==MotionEvent.ACTION_UP){final float x=e.getX(),y=e.getY();final float startX=downX,startY=downY;final boolean moved=dragged;final String partToPlace=selectedId;queueEvent(()->{
    // Resolve the initial hit on the GL thread immediately before acting. Reading
    // downHit on the UI thread here could race the queued ACTION_DOWN hit-test.
    int hit=NativeBuilder.hitTest(startX,startY);
    int[] cell=NativeBuilder.screenToGrid(x,y);
    if(hit!=0){if(moved)NativeBuilder.move(hit,cell[0],cell[1]);downHit[0]=hit;}
    else if(!moved){int id=NativeBuilder.place(partToPlace,cell[0],cell[1]);if(id!=0)downHit[0]=id;}
    String info=NativeBuilder.stats();status.post(()->status.setText(info));
   });return true;}
   return true;
  }
 }
 private static final class R implements GLSurfaceView.Renderer {
  public void onSurfaceCreated(GL10 gl,EGLConfig c){NativeBuilder.surfaceCreated();}
  public void onSurfaceChanged(GL10 gl,int w,int h){NativeBuilder.surfaceChanged(w,h);}
  public void onDrawFrame(GL10 gl){NativeBuilder.render();}
 }
}
