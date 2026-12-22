package org.libaichuan.shin;

import android.content.BroadcastReceiver;
import android.content.Context;
import android.content.Intent;
import android.content.IntentFilter;
import android.os.Build;
import org.libsdl.app.SDLActivity;

/** SDLActivity loads SDL2 and main, then invokes the game's SDL_main. */
public final class ShinActivity extends SDLActivity {
    private volatile boolean recreating;

    @Override
    public Intent registerReceiver(BroadcastReceiver receiver, IntentFilter filter) {
        // SDL 2.30.11 mixes its app-specific USB permission callback with
        // device attach/detach broadcasts, but uses the unflagged overload.
        if (Build.VERSION.SDK_INT >= 33 && filter.hasAction("org.libsdl.app.USB_PERMISSION")) {
            return super.registerReceiver(receiver, filter, Context.RECEIVER_NOT_EXPORTED);
        }
        return super.registerReceiver(receiver, filter);
    }

    @Override
    protected void onDestroy() {
        recreating = isChangingConfigurations();
        super.onDestroy();
    }

    @Override
    public void finish() {
        // SDL2 calls finish() from its game thread while onDestroy() joins it.
        // During a configuration change that would also close the replacement.
        if (!recreating) {
            super.finish();
        }
    }
}
