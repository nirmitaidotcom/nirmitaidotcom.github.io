# Nirmit AI interactive concepts

Open index.html to run the standalone lab. The main website embeds the same page with ?embed=1 and uses cell.wasm and doggu.png in its hero. The #doggu fragment goes directly to the virtual home assistant.

## Optical metrology

Open the cover or choose a part. The three geometries each have standard, oversized and short examples. The controller in src/cell.cpp uses one axial profile in millimetres to generate both the turned 3D mesh and the simulated telecentric image. Camera +X looks toward the white backlight on −X. No live camera data is used.

The sensor has 1024 × 928 pixels at 24 pixels/mm. The origin is the optical axis, 15 mm above the seating plane. At each row the image integrates 64 vertical subsamples and fractional horizontal pixel coverage. In the display, the support below the seating plane is shaded grey. Compare profile renders the mesh from the same axis.

The gauge averages 28 width scans across a straight section of the base, flange or shank and 28 top-edge measurements relative to the known seating plane. The drawing dimensions and limits are examples. Display resolution is not physical accuracy. This model omits real lens distortion, blur, alignment error, optical scattering, calibration error and measurement uncertainty. It cannot assess bore size or roundness from this single profile.

## Build

Use Node 22.15+ or 24+, a wasm32-capable clang++ and wasm-ld. Run sh build.sh from this directory. CXX and WASM_LD select the compiler and linker. The build writes index.html, cell.wasm and doggu.png. The signature of the browser API is in src/cell.cpp. The logo and fonts are embedded by src/bundle.mjs. Manrope is distributed under src/OFL.txt.
