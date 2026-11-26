gcc -fPIC -shared -o libdefs.so terrain_vis_def.c
gcc -fPIC -shared -o librandom.so -I ../include/ -I ../src/ ../src/random.c ../src/util.c ../src/glad.c -L. -ldefs -Wl,-rpath .
