package com.imgui.overlay;

import android.app.Activity;
import android.content.Intent;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.provider.Settings;
import android.widget.Button;
import android.widget.CheckBox;
import android.widget.Toast;

import java.io.File;
import java.io.FileOutputStream;
import java.io.InputStream;

public class MainActivity extends Activity {

    private static final int OVERLAY_PERMISSION_REQ = 1001;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        setContentView(R.layout.activity_main);

        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.M) {
            if (!Settings.canDrawOverlays(this)) {
                Intent intent = new Intent(Settings.ACTION_MANAGE_OVERLAY_PERMISSION,
                        Uri.parse("package:" + getPackageName()));
                startActivityForResult(intent, OVERLAY_PERMISSION_REQ);
                Toast.makeText(this, "\u8bf7\u6388\u4e88\u60ac\u6d6e\u7a97\u6743\u9650", Toast.LENGTH_LONG).show();
                return;
            }
        }

        CheckBox cbAntiRecord = findViewById(R.id.cb_anti_record);
        Button btnStart = findViewById(R.id.btn_start);

        btnStart.setOnClickListener(v -> {
            boolean antiRecord = cbAntiRecord.isChecked();
            launchOverlay(antiRecord);
        });
    }

    @Override
    protected void onActivityResult(int requestCode, int resultCode, Intent data) {
        super.onActivityResult(requestCode, resultCode, data);
        if (requestCode == OVERLAY_PERMISSION_REQ) {
            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.M) {
                if (Settings.canDrawOverlays(this)) {
                    recreate();
                } else {
                    Toast.makeText(this, "\u9700\u8981\u60ac\u6d6e\u7a97\u6743\u9650\u624d\u80fd\u8fd0\u884c", Toast.LENGTH_SHORT).show();
                    finish();
                }
            }
        }
    }

    private void launchOverlay(boolean antiRecord) {
        try {
            // Extract executable from assets
            File outDir = getFilesDir();
            File exeFile = new File(outDir, "AImGuiOverlay");
            if (!exeFile.exists()) {
                InputStream in = getAssets().open("AImGuiOverlay");
                FileOutputStream out = new FileOutputStream(exeFile);
                byte[] buf = new byte[8192];
                int n;
                while ((n = in.read(buf)) > 0) out.write(buf, 0, n);
                in.close();
                out.close();
                exeFile.setExecutable(true);
            }

            String cmd = "chmod 755 " + exeFile.getAbsolutePath() + " && " + exeFile.getAbsolutePath();
            if (antiRecord) {
                cmd += " --anti-record";
            }
            Runtime.getRuntime().exec(new String[]{"su", "-c", cmd});

            Toast.makeText(this, "\u5df2\u542f\u52a8", Toast.LENGTH_SHORT).show();
        } catch (Exception e) {
            Toast.makeText(this, "\u542f\u52a8\u5931\u8d25: " + e.getMessage(), Toast.LENGTH_LONG).show();
        }
    }
}
