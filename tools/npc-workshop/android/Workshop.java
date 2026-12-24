package org.pokednd.test;
import android.webkit.*;
public class Workshop extends android.app.Activity {
 public void onCreate(android.os.Bundle state){
  super.onCreate(state);
  WebView v=new WebView(this);
  setContentView(v);
  v.getSettings().setJavaScriptEnabled(true);
  v.getSettings().setDomStorageEnabled(true);
  v.setWebChromeClient(new WebChromeClient(){
   public boolean onConsoleMessage(ConsoleMessage m){
    android.util.Log.i("NPCQA",m.message());return true;
   }
  });
  v.loadUrl("file:///android_asset/index.html");
 }
}
