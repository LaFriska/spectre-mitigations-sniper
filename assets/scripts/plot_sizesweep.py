from plot_connected_dots import plot_connected_dots
import os

SNIPER_ROOT = os.environ['SNIPER_ROOT']

if SNIPER_ROOT == None:
    print("SNIPER_ROOT undefined: please run '. env.sh' in sniper root first")
    exit(1)

x = []

for i in range(18):
    x.append(i + 1)

# old data.
#STT = [0.56, 0.53, 0.41, 1.02, 4.50, 6.91, 10.96, 14.87, 18.08, 28.50, 30.78, 37.33, 41.60, 42.13, 39.13, 33.12, 39.61, 43.80]
#DE = [2.51,2.53,2.52,4.14,18.31,18.26,32.54,41.37,49.13,76.15,84.25,96.53,104.28,98.65,88.53,72.61,78.19,83.44]

DE = [2.51, 2.53, 2.52, 4.14, 18.31, 18.26, 32.54, 41.37, 49.13, 76.15, 84.25, 96.53, 104.28, 98.65, 88.53, 72.61, 78.19, 83.44]
STT = [0.56, 0.53, 0.41, 1.02, 4.50, 6.91, 10.96, 14.87, 18.08, 28.50, 30.78, 37.33, 41.60, 42.13, 39.13, 33.12, 39.61, 43.80]

plot_connected_dots(
    x=x,
    y_series=[STT, DE],
    labels=["STT", "DelayExecute"],
    colors=["red", "orange"],
    xlabel="$\log_2$ of graph size used",
    ylabel="CPI degradation compared to baseline experiment of same size (%)",
    title="Comparison of performance degradation of STT and DelayExecute over baseline performance running over different graph sizes",
    save_path=SNIPER_ROOT + "/assets/plots/sizesweep"
)
