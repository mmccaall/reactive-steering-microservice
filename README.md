# 2026-group-09

[![pipeline status](https://git.chalmers.se/courses/dit638/students/2026-group-09/badges/main/pipeline.svg)](https://git.chalmers.se/courses/dit638/students/2026-group-09/-/pipelines)

## 1. Set up the project

clone repository from remote:
```
git clone [PROJECT_LINK]
```
change directories to the project folder:
```
cd [PROJECT_FOLDER]
```
<i>Before running the project,
make sure to have the microservices `opendlv-vehicle-view` and `h264decoder` running.

e.g.:

`docker run --rm -i --init --net=bridge --name=opendlv-vehicle-view -v $PWD:/opt/vehicle-view/recordings -v /var/run/docker.sock:/var/run/docker.sock -p 8081:8081 chrberger/opendlv-vehicle-view:v0.0.64`

`docker run --rm -ti --net=bridge --ipc=host -e DISPLAY=host.docker.internal:0 -v /tmp:/tmp h264decoder:v0.0.5 --cid=253 --name=img`</i>

### To build the project:

#### using Docker:

1. build the docker image
    ```
    docker build -f Dockerfile -t my-opencv .
    ``` 
    <i>you can also pull the docker build directrly from GitLab registry using:</i> 
    ```
    docker pull registry.git.chalmers.se/courses/dit638/students/2026-group-09:v1.0.2
    ```

2. run the docker image
    
    for linux:
    ```
    docker run --rm -ti --net=host --ipc=host -v /tmp:/tmp my-opencv:latest --cid=253 --name=img --width=640 --height=480
    ```
    for macos (requires XQuarts running with `xhost + localhost` set):
    ```
    docker run --rm -ti --net=bridge --ipc=host -v /tmp:/tmp my-opencv:latest --cid=253 --name=img --width=640 --height=480 
    ```
    <i>or if you want to run the build pulled from registry, specify `registry.git.chalmers.se/courses/dit638/students/2026-group-09:v1.0.2` instead of `my-opencv:latest`.</i>

#### using CMake:

1. make target directory for build
    ```
    mkdir build
    ```
2. change directory to the `build` directory
    ```
    cd build
    ```
3. run `cmake` to generate build system
    ```
    cmake ..
    ```
4. run `make` to build the actual executable
    ```
    make
    ```
to run the executable, make sure you use the arguments: 

`--cid=253 --name=img --width=640 --height=480`

## 2. Team work guidelines

### Adding new features:
Branch from `main` → develop → open pull request → code review → merge

### Fixing unexpected behaviour in existing features:
Replicate issue → create fix branch → implement fix → open pull request with clear description of root cause and solution → code review → merge

## 3. Commit message guidelines

making a commit:

`git commit -m "#1 [COMMIT MESSAGE]"`

where:

`#1` – number of the issue/feature (linked to GitLab issues)

`[COMMIT MESSAGE]` – explanation of the changes and additions of the commit

Commit messages use the imperative mood (e.g., "Add feature", not "Added feature”). Subject lines limited to ~50 characters.
