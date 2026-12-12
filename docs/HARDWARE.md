# Omega hardware view • 0.7.0

Extract the entire Windows archive. Keep Omega.panel beside HEM_CounterWave_Studio.exe. The panel is read once at launch. Maximize the window. The view needs 1088 × 612 client pixels at 100% scaling. Compact view is used below the scaled minimum or when textures cannot load. Compact switches to the full report layout. Hardware switches back when there is room.

Import a track. Analyze Song scans it. Scroll the left column to review and approve individual renders. The Findings tab accepts your description. Light means Gentle Clean. Use Space to listen and keys 1–7 to switch. DIFF is input minus render. ADD has the opposite sign. Select an individual stage in the left column after a render with individual corrections enabled. The waveform includes the original for combined comparisons and shows both removed lanes separately.

Drag a metal knob vertically, or focus it and use Shift with left or right. Double-click to reset. The top control changes monitoring from −40 to 0 dB. The lower control adds up to 30 dB for listening to changes. Begin at zero boost and raise it carefully. Neither changes exports. The stereo bars show the latest output block's sample peaks from −48 to 0 dBFS. They are idle when paused. They do not measure true peak or integrated loudness.

## Implementation and limits

The two rotary controls project cylindrical walls, beveled rings and textured cap triangles with an orthographic camera. The sampling coordinates use the unmarked half of the metal face. The chassis and transport buttons use supplied image textures with independent hit targets. The rest of the console is 2D. The reference screenshots supply no meter, track or analysis data.

The spectrogram samples 768 positions across the visible interval. Each column uses 1024 samples with a periodic Hann window, zero padding at edges, and peak magnitude over channels and bins in each of 160 linear frequency rows. The palette spans −100 to 0 dBFS for bin-centered sinusoids. This sparse overview can miss brief events. Zoom the waveform to inspect a shorter interval. Click the spectrum to seek. It follows the selected track before monitoring gain. Opposite residual signs have identical magnitude. The overview fills incrementally on the GUI thread. The full-song scan is separate.

## Building the optional texture file

The public source omits proprietary artwork. With the two corresponding original 2720 × 1530 images and Python with Pillow installed, run

    python tools/pack_panel.py chassis.jpg controls.png Omega.panel

The file contains HEMGL005 followed by two packed 8-bit RGBA textures in row order. Place it beside the executable. No Python dependency is needed for playback. Compiling without the file retains the compact interface.
