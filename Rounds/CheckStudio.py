"""Check the art that ships with the source without writing over any of it.

python -B Rounds/CheckStudio.py --blender
Requires Visual Studio with x64 C++ tools and NumPy, Pillow and SciPy.
The optional flag reopens models in Blender 5.3 in background mode.
"""
from pathlib import Path
from tempfile import TemporaryDirectory
from subprocess import check_output, run
import argparse, os, shutil, sys

root = Path(__file__).resolve().parents[1]
art = root / "Art"
portraits = art / "Portraits"

def compiler_env(env):
    if shutil.which("cl.exe"):
        return env
    installer = Path(os.environ["ProgramFiles(x86)"]) / "Microsoft Visual Studio/Installer"
    where = installer / "vswhere.exe"
    path = check_output([str(where), "-latest", "-products", "*", "-requires",
                         "Microsoft.VisualStudio.Component.VC.Tools.x86.x64",
                         "-property", "installationPath"], text=True).strip()
    setup = Path(path) / "VC/Auxiliary/Build/vcvars64.bat"
    if not path or not setup.is_file():
        raise RuntimeError("Could not find the C++ compiler. Run from an x64 Developer PowerShell.")
    out = check_output(f'"{setup}" >NUL && set', shell=True, text=True, env=env)
    env.update(dict(row.split("=",1) for row in out.splitlines() if "=" in row and not row.startswith("=")))
    return env

def verify(tmp, options):
    env = dict(os.environ)
    env.update(FLUX_ART_REPORT=str(tmp), TMP=str(tmp), TEMP=str(tmp), OMP_NUM_THREADS="1",
               OPENBLAS_NUM_THREADS="1", MKL_NUM_THREADS="1", PYTHONDONTWRITEBYTECODE="1")
    flags = compiler_env(dict(env))
    cl = shutil.which("cl.exe", path=flags.get("Path", flags.get("PATH")))
    assert cl
    def compile_one(source, name):
        exe = tmp / (name + ".exe")
        run([cl, "/nologo", "/std:c++20", "/W4", "/utf-8", "/EHsc", "/O2", "/fp:fast",
             str(source), "/Fe:" + str(exe)], cwd=tmp, env=flags, check=True)
        return exe
    def python_file(file, args=(), cwd=root):
        run([sys.executable, "-B", str(file), *args], check=True, cwd=cwd, env=env)

    layout = compile_one(art / "ConcourseCheck.cpp", "Mounts")
    expected = (art/"ConcourseMounts.csv").read_text().splitlines()
    actual = check_output([layout], cwd=tmp, env=env, text=True).splitlines()
    assert len(expected) == 1018 and actual == expected, "Art placements no longer match the engine"
    for check in ("ConcourseQA.py", "HorizonQA.py"):
        python_file(art / check)
    python_file(art / "LacquerTile.py", ["--verify"])

    # Keep the native pose trace and projection output in the temporary folder.
    work = tmp / "Art/Portraits"
    work.mkdir(parents=True)
    for name in ("Assign.py", "Studio.py", "Validate.py", "counts.json"):
        shutil.copyfile(portraits / name, work / name)
    models = tmp / "Content/Models"
    models.mkdir(parents=True)
    for pattern in ("deck_*.tri", "lyra_orrery.tri", "beryl_foundry.tri"):
        for file in (root/"Content/Models").glob(pattern):
            shutil.copyfile(file, models/file.name)
    poses = compile_one(portraits / "Check.cpp", "Poses")
    run([poses], cwd=work, env=env, check=True)
    python_file(work / "Validate.py", cwd=work)

    if options.blender:
        app = options.blender
        if app == "auto":
            app = shutil.which("blender") or (Path(os.environ["ProgramFiles"]) / "Blender Foundation/Blender 5.3/blender.exe")
        for name, project in [("Portraits/Reopen.py", None), ("CourierReopen.py", None),
                              ("HorizonReopen.py", "Horizon.blend")]:
            args = [str(app), "--background", "--factory-startup", "--disable-autoexec", "-t", "1"]
            if project:
                args.append(str(art/project))
            run([*args, "--python-exit-code", "1", "--python", str(art/name)], cwd=tmp, env=env, check=True)
    print("Studio checks passed", "including Blender" if options.blender else "without Blender")

if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--blender", nargs="?", const="auto", metavar="PATH")
    args = parser.parse_args()
    with TemporaryDirectory(prefix="flux-studio-") as tmp:
        verify(Path(tmp), args)
