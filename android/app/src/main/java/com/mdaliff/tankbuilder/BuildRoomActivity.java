package com.mdaliff.tankbuilder;
import android.app.Activity;
import android.opengl.GLSurfaceView;
import android.os.Bundle;
import android.widget.FrameLayout;
import android.widget.TextView;
import android.view.Gravity;
import android.graphics.Color;
import javax.microedition.khronos.egl.EGLConfig;
import javax.microedition.khronos.opengles.GL10;
public final class BuildRoomActivity extends Activity {
 private BuilderView view;
 @Override public void onCreate(Bundle b){super.onCreate(b);view=new BuilderView();FrameLayout root=new FrameLayout(this);root.addView(view);TextView label=new TextView(this);label.setText("BUILD ROOM • Native C++ core • Tap canvas to place test block");label.setTextColor(Color.WHITE);label.setBackgroundColor(0xAA172635);label.setPadding(18,12,18,12);root.addView(label,new FrameLayout.LayoutParams(-2,-2,Gravity.TOP|Gravity.CENTER_HORIZONTAL));setContentView(root);}
 @Override protected void onPause(){super.onPause();if(view!=null)view.onPause();}
 @Override protected void onResume(){super.onResume();if(view!=null)view.onResume();}
 private final class BuilderView extends GLSurfaceView {
  BuilderView(){super(BuildRoomActivity.this);setEGLContextClientVersion(2);setRenderer(new R());setRenderMode(GLSurfaceView.RENDERMODE_CONTINUOUSLY);NativeBuilder.registerPart("test_block",1,1,1);}
  @Override public boolean onTouchEvent(android.view.MotionEvent e){if(e.getAction()==android.view.MotionEvent.ACTION_UP){int x=Math.max(0,(int)(e.getX()/48)),y=Math.max(0,(int)(e.getY()/48));queueEvent(()->NativeBuilder.place("test_block",x,y));return true;}return true;}
 }
 private static final class R implements GLSurfaceView.Renderer {
  public void onSurfaceCreated(GL10 gl,EGLConfig c){NativeBuilder.surfaceCreated();}
  public void onSurfaceChanged(GL10 gl,int w,int h){NativeBuilder.surfaceChanged(w,h);}
  public void onDrawFrame(GL10 gl){NativeBuilder.render();}
 }
}
