package com.mdaliff.tankbuilder;
import android.app.Activity;
import android.os.Bundle;
import android.content.SharedPreferences;
import android.graphics.*;
import android.view.*;
import android.widget.*;
import org.json.*;
import java.io.*;

public final class TestArenaActivity extends Activity {
 private SharedPreferences prefs; private TextView info;
 private String[] names,ids; private static final String[] KEYS={"A","B","C","D","<",">"};
 private int dp(int n){return (int)(n*getResources().getDisplayMetrics().density+.5f);}
 private Button btn(String s){Button b=new Button(this);b.setText(s);b.setAllCaps(false);return b;}
 public void onCreate(Bundle b){super.onCreate(b);setRequestedOrientation(0);prefs=getSharedPreferences("arena_controls",0);loadItems();
  FrameLayout root=new FrameLayout(this);root.addView(new Sky(this),new FrameLayout.LayoutParams(-1,-1));
  LinearLayout top=new LinearLayout(this);top.setGravity(Gravity.CENTER_VERTICAL);TextView title=new TextView(this);title.setText("TEST ARENA");title.setTextColor(-1);title.setTextSize(18);top.addView(title,new LinearLayout.LayoutParams(0,dp(52),1));
  Button custom=btn("CUSTOM ROOM");custom.setOnClickListener(v->customRoom());top.addView(custom);Button back=btn("BUILD ROOM");back.setOnClickListener(v->finish());top.addView(back);
  root.addView(top,new FrameLayout.LayoutParams(-1,dp(56),Gravity.TOP));
  info=new TextView(this);info.setText("Empty platform • Connect controls in CUSTOM ROOM");info.setTextColor(-1);info.setGravity(Gravity.CENTER);info.setShadowLayer(3,1,1,Color.BLACK);FrameLayout.LayoutParams inf=new FrameLayout.LayoutParams(-1,dp(40),Gravity.TOP);inf.topMargin=dp(58);root.addView(info,inf);
  LinearLayout bottom=new LinearLayout(this);bottom.setPadding(dp(8),dp(4),dp(8),dp(6));bottom.setGravity(Gravity.CENTER_VERTICAL);
  LinearLayout abcd=new LinearLayout(this);for(String k:new String[]{"A","B","C","D"}){Button x=btn(k);x.setTextSize(19);x.setOnClickListener(v->press(k));abcd.addView(x,new LinearLayout.LayoutParams(dp(52),dp(54)));}bottom.addView(abcd,new LinearLayout.LayoutParams(0,-2,1));
  TextView wl=new TextView(this);wl.setText("WHEEL ");wl.setTextColor(-1);bottom.addView(wl);
  Button l=btn("<");l.setTextSize(22);l.setOnClickListener(v->press("<"));bottom.addView(l,new LinearLayout.LayoutParams(dp(58),dp(58)));
  Button r=btn(">");r.setTextSize(22);r.setOnClickListener(v->press(">"));bottom.addView(r,new LinearLayout.LayoutParams(dp(58),dp(58)));
  root.addView(bottom,new FrameLayout.LayoutParams(-1,dp(72),Gravity.BOTTOM));setContentView(root);
 }
 private void loadItems(){try{InputStream in=getAssets().open("part_catalogue.json");ByteArrayOutputStream o=new ByteArrayOutputStream();byte[] b=new byte[4096];int n;while((n=in.read(b))>0)o.write(b,0,n);JSONArray cats=new JSONObject(new String(o.toByteArray(),"UTF-8")).getJSONArray("categories");java.util.ArrayList<String> ns=new java.util.ArrayList<>(),is=new java.util.ArrayList<>();ns.add("Not connected");is.add("");for(int c=0;c<cats.length();c++){JSONArray a=cats.getJSONObject(c).getJSONArray("items");for(int j=0;j<a.length();j++){JSONObject p=a.getJSONObject(j);ns.add(p.getString("name"));is.add(p.getString("id"));}}names=ns.toArray(new String[0]);ids=is.toArray(new String[0]);}catch(Exception e){names=new String[]{"Not connected"};ids=new String[]{""};}}
 private void press(String k){String id=prefs.getString(k,""),name=prefs.getString(k+"_name","");if(id.isEmpty()){info.setText(k+" not connected • CUSTOM ROOM kholo");return;}if(k.equals("<")||k.equals(">"))info.setText(k+" → "+name+" • "+(k.equals("<")?"left":"right")+" movement control");else info.setText(k+" → "+name+" • decorative module activated");}
 private void customRoom(){LinearLayout box=new LinearLayout(this);box.setPadding(dp(12),dp(8),dp(12),dp(8));box.setOrientation(1);TextView h=new TextView(this);h.setText("CUSTOM ROOM — connect any item to A/B/C/D/< />");h.setTextSize(17);box.addView(h);Spinner[] ss=new Spinner[6];for(int i=0;i<6;i++){LinearLayout row=new LinearLayout(this);TextView label=new TextView(this);label.setText(KEYS[i]+"  →  ");row.addView(label,new LinearLayout.LayoutParams(dp(48),-2));Spinner s=new Spinner(this);ArrayAdapter<String> ad=new ArrayAdapter<>(this,android.R.layout.simple_spinner_item,names);ad.setDropDownViewResource(android.R.layout.simple_spinner_dropdown_item);s.setAdapter(ad);int selected=0;String old=prefs.getString(KEYS[i],"");for(int j=0;j<ids.length;j++)if(ids[j].equals(old)){selected=j;break;}s.setSelection(selected);row.addView(s,new LinearLayout.LayoutParams(0,dp(46),1));box.addView(row);ss[i]=s;}
  new android.app.AlertDialog.Builder(this).setView(box).setPositiveButton("SAVE",(d,w)->{SharedPreferences.Editor e=prefs.edit();for(int i=0;i<6;i++){int j=ss[i].getSelectedItemPosition();e.putString(KEYS[i],ids[j]);e.putString(KEYS[i]+"_name",names[j]);}e.apply();info.setText("Saved! A/B/C/D and wheel connections ready.");}).setNegativeButton("CANCEL",null).show();
 }
 private final class Sky extends View{Paint p=new Paint(3);Sky(android.content.Context c){super(c);}protected void onDraw(Canvas c){float w=getWidth(),h=getHeight();p.setShader(new LinearGradient(0,0,0,h,0xff5ab5ef,0xffdff5ff,Shader.TileMode.CLAMP));c.drawRect(0,0,w,h,p);p.setShader(null);cloud(c,w*.18f,h*.22f);cloud(c,w*.53f,h*.17f);cloud(c,w*.83f,h*.29f);p.setColor(0xff79c96a);c.drawRect(0,h*.77f,w,h*.80f,p);p.setColor(0xffb8bec3);c.drawRect(0,h*.80f,w,h*.92f,p);p.setColor(0xff777f86);c.drawRect(0,h*.92f,w,h,p);p.setColor(-1);p.setStrokeWidth(3);c.drawLine(0,h*.80f,w,h*.80f,p);}
 private void cloud(Canvas c,float x,float y){p.setColor(0xfff8fdff);c.drawCircle(x,y,dp(17),p);c.drawCircle(x+dp(17),y-dp(7),dp(21),p);c.drawCircle(x+dp(38),y,dp(16),p);c.drawRoundRect(x-dp(3),y,x+dp(42),y+dp(13),dp(8),dp(8),p);}}
}