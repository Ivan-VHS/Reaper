# Reaper — DIND Motion Studio adapter v1

Reaper exposes Motion Studio project validation and declarative render planning through the existing first-party application registry. It does not create a second registry, change Reaper language semantics, access project files, or start Blender/FFmpeg.

- Application ID: `motion_studio`.
- Project schema: `dind.motion-project.v1`.
- Tasks: `catalog`, `validate`, `plan`.
- All handlers are JSON-in/JSON-out and side-effect free.
- A render plan remains a plan; Duck capability admission and DIND's explicit render action own all consequential local operations.

Run:

```sh
python -m reaper apps describe motion_studio
python -m unittest tests.test_motion_studio -v
```
