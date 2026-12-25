package com.mdaliff.tankbuilder;
public final class NativeBuilder {
 static { System.loadLibrary("tankbuilder"); }
 private NativeBuilder() {}
 public static native void surfaceCreated(); public static native void surfaceChanged(int width,int height); public static native void render();
 public static native boolean registerPart(String id,int width,int height,float mass); public static native int place(String id,int x,int y);
 public static native boolean move(int instanceId,int x,int y); public static native boolean rotate(int instanceId,int degrees); public static native boolean remove(int instanceId);
 public static native String snapshot(); public static native boolean setJointState(float screenX,float screenY,boolean strong); public static native String stats(); public static native void panZoom(float dx,float dy,float zoom); public static native void gestureTransform(float dx,float dy,float zoomFactor); public static native int hitTest(float screenX,float screenY); public static native int[] screenToGrid(float screenX,float screenY);
}
