package com.imgui.overlay;

import android.content.Context;
import android.opengl.GLSurfaceView;

import javax.microedition.khronos.egl.EGLConfig;
import javax.microedition.khronos.opengles.GL10;

public class GLES3JNIView extends GLSurfaceView implements GLSurfaceView.Renderer {

    public GLES3JNIView(Context context) {
        super(context);
        setEGLConfigChooser(8, 8, 8, 8, 16, 0);
        getHolder().setFormat(-3); // RGBA_8888 transparent
        setEGLContextClientVersion(3);
        setRenderer(this);
    }

    @Override
    public void onDrawFrame(GL10 gl) {
        nativeStep();
    }

    @Override
    public void onSurfaceChanged(GL10 gl, int width, int height) {
        nativeResize(width, height);
    }

    @Override
    public void onSurfaceCreated(GL10 gl, EGLConfig config) {
        nativeInit();
    }

    @Override
    protected void onDetachedFromWindow() {
        super.onDetachedFromWindow();
        imguiShutdown();
    }

    // Native methods
    public static native void nativeInit();
    public static native void nativeResize(int width, int height);
    public static native void nativeStep();
    public static native void imguiShutdown();
    public static native void MotionEventClick(boolean down, float posX, float posY);
    public static native String getWindowRect();
    public static native void setRealResolution(int width, int height);
}