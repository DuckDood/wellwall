# Wellwall
## Image generator using gravity wells and Mandelbrot sets, written in C, with SDL3 and OpenGL.
![planet mode image](planet.png)
![mandelbrot mode image](mandelbrot.png)
## Try it out
You can find a web build [here](https://duckdood.github.io/terra/wellwall)

## Building locally (tested on GNU/Linux with GCC)
Requires SDL3 headers.
```
git clone https://github.com/DuckDood/wellwall
cd wellwall
make
```
This will put an executable in the build/ directory.

## Credits
HUGE inspiration from [2swap](https://www.youtube.com/@twoswap), specifically the [༄ GRAVITY BASINS ࿐](https://www.youtube.com/watch?v=LavXSS5Xtbg) and [Mandelbrot's Evil Twin](https://www.youtube.com/watch?v=Ed1gsyxxwM0) videos.
[Wikipedia's page on mandelbrot plotting](https://en.wikipedia.org/wiki/Plotting_algorithms_for_the_Mandelbrot_set) for getting smoother coloring on Mandelbrot mode.
[Emscripten](https://emscripten.org/), an excellent library for compiling C, SDL3, and OpenGL code to WASM and WebGL.

## AI use
At most the AI overview on Google search.

## Technical info
The best thing to do understand planet mode is watch the gravity basins 2swap video, but I'll give a quick rundown here: in the planet mode, each pixel is simulated as a physics body that is affected by the gravity of the planets. The pixel will be the color of whichever planet the body falls into.  
In the Mandelbrot mode, it uses the normal z^2 + c formula for plotting the Mandelbrot set (each pixel's position is set as c (as a complex number) and it repeats the formula z = z^2 + c. If z shoots off to infinity, it's outside the set, otherwise inside), but each iteration of z^2 + c the gravity at position z is subtracted from the equation, so it becomes z^2 + c - gravity_at_z.
