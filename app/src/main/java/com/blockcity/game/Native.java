package com.blockcity.game;

public class Native {
    static { System.loadLibrary("blockcity"); }
    public static native void init();
    public static native void resize(int w, int h);
    public static native void frame();
    public static native void input(float jx, float jy, int fire);
    public static native void enter();
    public static native int hp();
    public static native int cash();
}