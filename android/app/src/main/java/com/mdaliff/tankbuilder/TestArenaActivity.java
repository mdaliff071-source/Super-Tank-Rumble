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
 private String[] names,ids; private JSONArray builtParts=new JSONArray(); private static final String[] KEYS={"A","B","C","D","<",">"};
 private int dp(int n){return (int)(n*getResources().getDisplayMetrics().density+.5f);}
 private Button btn(String s){Button b=new Button(this);b.setText(s);b.setAllCaps(false);return b;}
 public void onCreate(Bundle b){super.onCreate(b);setRequestedOrientation(0);prefs=getSharedPreferences("arena_controls",0);loadItems();try{builtParts=new JSONArray(NativeBuilder.snapshot());}catch(Exception ignored){}
  FrameLayout root=new FrameLayout(this);stage=new ArenaStage(this);root.addView(stage,new FrameLayout.LayoutParams(-1,-1));
  LinearLayout top=new LinearLayout(this);top.setGravity(Gravity.CENTER_VERTICAL);top.setPadding(dp(8),0,dp(8),0);
  TextView title=new TextView(this);title.setText("TEST ARENA");title.setTextColor(-1);title.setTextSize(18);top.addView(title,new LinearLayout.LayoutParams(0,dp(52),1));
  Button custom=btn("CUSTOM ROOM");custom.setOnClickListener(v->customRoom());top.addView(custom);Button back=btn("BUILD ROOM");back.setOnClickListener(v->finish());top.addView(back);
  root.addView(top,new FrameLayout.LayoutParams(-1,dp(56),Gravity.TOP));
  info=new TextView(this);info.setText("Test platform • Connect utility parts in CUSTOM ROOM");info.setTextColor(-1);info.setGravity(Gravity.CENTER);info.setShadowLayer(3,1,1,Color.BLACK);FrameLayout.LayoutParams inf=new FrameLayout.LayoutParams(-1,dp(40),Gravity.TOP);inf.topMargin=dp(58);root.addView(info,inf);
  LinearLayout bottom=new LinearLayout(this);bottom.setPadding(dp(8),dp(4),dp(8),dp(6));bottom.setGravity(Gravity.CENTER_VERTICAL);
  LinearLayout abcd=new LinearLayout(this);for(String k:new String[]{"A","B","C","D"}){Button x=btn(k);x.setTextSize(19);x.setOnClickListener(v->press(k));abcd.addView(x,new LinearLayout.LayoutParams(dp(52),dp(54)));}bottom.addView(abcd,new LinearLayout.LayoutParams(0,-2,1));
  TextView wl=new TextView(this);wl.setText("DRIVE ");wl.setTextColor(-1);bottom.addView(wl);
  Button l=btn("<");l.setTextSize(22);l.setOnClickListener(v->drive(-1));bottom.addView(l,new LinearLayout.LayoutParams(dp(58),dp(58)));
  Button r=btn(">");r.setTextSize(22);r.setOnClickListener(v->drive(1));bottom.addView(r,new LinearLayout.LayoutParams(dp(58),dp(58)));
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
  private final Paint p=new Paint(3);private final HashSet<String> active=new HashSet<>();private final java.util.HashMap<String,String> labels=new java.util.HashMap<>();private float vehicleX;private float density;
  ArenaStage(android.content.Context c){super(c);density=getResources().getDisplayMetrics().density;}
  boolean isActive(String k){return active.contains(k);}
  void toggle(String k,String name){if(active.contains(k))active.remove(k);else active.add(k);labels.put(k,name);invalidate();}
  void clearControls(){active.clear();labels.clear();invalidate();}
  void drive(int d){vehicleX=Math.max(-getWidth()*.28f,Math.min(getWidth()*.28f,vehicleX+d*dp(24)));invalidate();}
  private void fill(Canvas c,int color){p.setColor(color);p.setStyle(Paint.Style.FILL);}
  private void cloud(Canvas c,float x,float y){fill(c,0xfff8fdff);c.drawCircle(x,y,dp(17),p);c.drawCircle(x+dp(17),y-dp(7),dp(21),p);c.drawCircle(x+dp(38),y,dp(16),p);c.drawRoundRect(x-dp(3),y,x+dp(42),y+dp(13),dp(8),dp(8),p);}
  protected void onDraw(Canvas c){float w=getWidth(),h=getHeight();p.setShader(new LinearGradient(0,0,0,h,0xff58b5ef,0xffe0f5ff,Shader.TileMode.CLAMP));c.drawRect(0,0,w,h,p);p.setShader(null);
   cloud(c,w*.16f,h*.22f);cloud(c,w*.53f,h*.17f);cloud(c,w*.82f,h*.28f);
   fill(c,0xff79c96a);c.drawRect(0,h*.77f,w,h*.80f,p);fill(c,0xffb9c0c5);c.drawRect(0,h*.80f,w,h*.92f,p);fill(c,0xff777f86);c.drawRect(0,h*.92f,w,h,p);fill(c,0xffe4e8ea);p.setStrokeWidth(dp(3));c.drawLine(0,h*.80f,w,h*.80f,p);
   float cx=w*.5f+vehicleX,cy=h*.67f,scale=Math.min((w-dp(80))/(12f*48f),(h*.52f)/(8f*48f));
   if(builtParts.length()==0){fill(c,0xff526d78);p.setTextSize(dp(15));p.setTextAlign(Paint.Align.CENTER);c.drawText("No parts in Build Room yet",w*.5f,cy,p);}
   else{c.save();c.translate(cx-(12f*48f*scale)*.5f,cy-(8f*48f*scale)*.5f);c.scale(scale,scale);
    for(int i=0;i<builtParts.length();i++){try{JSONObject part=builtParts.getJSONObject(i);float px=(float)part.getDouble("x"),py=(float)part.getDouble("y"),pw=(float)part.getDouble("w"),ph=(float)part.getDouble("h");String id=part.optString("id","part");int rot=part.optInt("rotation",0);c.save();c.rotate(rot,px+pw*.5f,py+ph*.5f);
      fill(c,0xff263640);c.drawRoundRect(px+2,py+3,px+pw-2,py+ph-2,5,5,p);
      int face=(id.contains("frame")?0xff587887:(id.contains("wheel")||id.contains("track")?0xff8c9a9d:(id.contains("armor")||id.contains("armour")?0xffc18a42:0xff738c95)));
      fill(c,face);if(id.contains("frame")){p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(Math.max(5,Math.min(pw,ph)*.13f));c.drawRect(px+4,py+4,px+pw-4,py+ph-4,p);p.setStyle(Paint.Style.FILL);}else c.drawRoundRect(px+3,py+3,px+pw-3,py+ph-3,4,4,p);
      fill(c,0xffe6ad4c);float[][] pts={{px+pw*.5f,py},{px+pw,py+ph*.5f},{px+pw*.5f,py+ph},{px,py+ph*.5f}};for(float[] q:pts)c.drawCircle(q[0],q[1],Math.max(2.5f,Math.min(pw,ph)*.055f),p);
      c.restore();}catch(Exception ignored){}}
    c.restore();}
   p.setTextAlign(Paint.Align.CENTER);
   if(!active.isEmpty()){p.setTextSize(dp(11));p.setColor(Color.WHITE);StringBuilder s=new StringBuilder("ACTIVE: ");for(String k:new String[]{"A","B","C","D"})if(active.contains(k))s.append(k).append(" ").append(labels.get(k)).append("   ");c.drawText(s.toString(),w*.5f,h*.90f,p);}
  }
 }
}
