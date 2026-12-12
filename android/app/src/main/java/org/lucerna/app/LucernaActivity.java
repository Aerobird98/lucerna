package org.lucerna.app;

import org.libsdl.app.SDLActivity;

// Runs the Lucerna program (libmain.so, SDL linked into it) on the game the
// package carries, as `lucerna <game>/main.nox` would.
public class LucernaActivity extends SDLActivity {
    @Override
    protected String[] getLibraries() {
        return new String[] {"main"};
    }

    @Override
    protected String[] getArguments() {
        return new String[] {BuildConfig.GAME + "/main.nox"};
    }
}
