package com.blockcity.game;

import android.app.Activity;
import android.opengl.GLSurfaceView;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.view.MotionEvent;
import android.view.WindowManager;
import android.widget.Button;
import android.widget.TextView;
import javax.microedition.khronos.egl.EGLConfig;
import javax.microedition.khronos.opengles.GL10;

public class MainActivity extends Activity {
    GLSurfaceView gl; TextView hud;
    float jx, jy, ox, oy; int jid = -1, fire = 0;
    Handler h = new Handler(Looper.getMainLooper());

    @Override protected void onCreate(Bundle b) {
        super.onCreate(b);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        setContentView(R.layout.activity_main);
        gl = findViewById(R.id.glview);
        hud = findViewById(R.id.hud);
        gl.setEGLContextClientVersion(2);
        gl.setRenderer(new GLSurfaceView.Renderer() {
            public void onSurfaceCreated(GL10 g, EGLConfig c) { Native.init(); }
            public void onSurfaceChanged(GL10 g, int w, int hh) { Native.resize(w, hh); }
            public void onDrawFrame(GL10 g) { Native.frame(); }
        });
        gl.setOnTouchListener((v, e) -> {
            int a = e.getActionMasked(), i = e.getActionIndex();
            if (a == MotionEvent.ACTION_DOWN || a == MotionEvent.ACTION_POINTER_DOWN) {
                if (jid < 0 && e.getX(i) < v.getWidth() / 2f) { jid = e.getPointerId(i); ox = e.getX(i); oy = e.getY(i); }
            } else if (a == MotionEvent.ACTION_MOVE && jid >= 0) {
                int k = e.findPointerIndex(jid);
                if (k >= 0) {
                    float dx = (e.getX(k) - ox) / 110f, dy = (e.getY(k) - oy) / 110f;
                    float m = (float) Math.hypot(dx, dy);
                    if (m > 1) { dx /= m; dy /= m; }
                    jx = dx; jy = dy;
                }
            } else if ((a == MotionEvent.ACTION_UP || a == MotionEvent.ACTION_POINTER_UP || a == MotionEvent.ACTION_CANCEL)
                    && e.getPointerId(i) == jid) { jid = -1; jx = 0; jy = 0; }
            Native.input(jx, jy, fire);
            return true;
        });
        Button bf = findViewById(R.id.btnFire);
        bf.setOnTouchListener((v, e) -> {
            if (e.getAction() == MotionEvent.ACTION_DOWN) fire = 1;
            if (e.getAction() == MotionEvent.ACTION_UP || e.getAction() == MotionEvent.ACTION_CANCEL) fire = 0;
            Native.input(jx, jy, fire);
            return true;
        });
        findViewById(R.id.btnCar).setOnClickListener(v -> Native.enter());
        h.post(new Runnable() { public void run() {
            hud.setText("HP " + Native.hp() + "    $" + Native.cash());
            h.postDelayed(this, 200);
        }});
    }
    @Override protected void onPause() { super.onPause(); gl.onPause(); }
    @Override protected void onResume() { super.onResume(); gl.onResume(); }
}