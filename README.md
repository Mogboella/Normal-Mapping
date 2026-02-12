# Lab 3 - Bump and Normal Mapping

This lab implements a shader for an object that demonstrates bump and normal mapping. The scene loads three models and includes a cubemap skybox for environment context.

## Features

- Bump mapping and normal mapping in `shaders/main.frag`
- Three loaded models from `assets/models/`
- Cubemap skybox using `shaders/skybox.vert` and `shaders/skybox.frag`

## Project Structure

```
Lab3/
├── src/
│   └── main.cpp
├── include/
│   ├── camera.h
│   ├── model.h
│   └── shaders.h
├── shaders/
│   ├── main.vert
│   ├── main.frag
│   ├── skybox.vert
│   └── skybox.frag
├── assets/
│   ├── models/
│   └── skybox/
├── build.sh
├── run.sh
└── CMakeLists.txt
```

## Build

```bash
chmod +x build.sh
./build.sh
```

## Run

```bash
chmod +x run.sh
./run.sh
```

## References

- Rock model: [https://skfb.ly/6tyVu](https://skfb.ly/6tyVu)
- Cube model: [https://skfb.ly/6wCK8](https://skfb.ly/6wCK8)
- Lemon model: [https://polyhaven.com/a/lemon](https://polyhaven.com/a/lemon)
- Bench model : [https://polyhaven.com/a/wooden_stool_02](https://polyhaven.com/a/wooden_stool_02)
- Cubemap/Skybox : [Moon Lab](https://polyhaven.com/a/moon_lab)
