# key_code
This folder contains the code that runs on the Pi Pico 2W when the piano is active.

## Visualizing Data
You can view the live data coming in from the board's sensors using a simple python matplotlib program. First, set up the following virtual environment in the `key_code/` directory:

```bash
python3 -m venv .venv
source .venv/bin/activate
pip install -r key_code/python_visualizer/requirements.txt
python plotter.py
```

Then, with the Pico connected to your computer via USB, you can `run python python_visualizer/plotter.py` in the directory. 