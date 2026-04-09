import pandas as pd
import matplotlib.pyplot as plt
import os

def create_dir(path):
    if not os.path.exists(path):
        os.makedirs(path)

output_root = "plots"
create_dir(output_root)

def get_filename(scenario, algo, param):
    if scenario == 'Wired':
        return f"{algo}_Wired_{param}.csv"
    else:
        return f"{algo}_{param}.csv"   # packetRate as-is, no lowercase

params_by_scenario = {
    'Wired':    ['nodes', 'flows', 'packetRate'],
    'Wireless': ['nodes', 'flows', 'packetRate', 'speed'],
}

metrics_by_scenario = {
    'Wired':    ['Throughput(Kbps)', 'AvgDelay(ms)', 'PDR(%)', 'DropRatio(%)'],
    'Wireless': ['Throughput(Kbps)', 'AvgDelay(ms)', 'PDR(%)', 'DropRatio(%)', 'Energy(J)'],
}

def clean_name(metric):
    return (metric
            .replace('Throughput(Kbps)', 'Throughput')
            .replace('AvgDelay(ms)',      'AvgDelay')
            .replace('PDR(%)',            'PDR')
            .replace('DropRatio(%)',      'DropRatio')
            .replace('Energy(J)',         'Energy'))

algos  = ['reno', 'renoJ', 'renoJmod']
colors = {'reno': 'blue', 'renoJ': 'orange', 'renoJmod': 'green'}

for scenario in ['Wired', 'Wireless']:
    scenario_dir = os.path.join(output_root, scenario)
    create_dir(scenario_dir)

    for param in params_by_scenario[scenario]:
        for metric in metrics_by_scenario[scenario]:
            plt.figure(figsize=(10, 6))
            data_found = False

            for algo in algos:
                fname = get_filename(scenario, algo, param)
                if not os.path.exists(fname):
                    print(f"  [MISSING] {fname}")
                    continue
                try:
                    df = pd.read_csv(fname)
                    df.columns = df.columns.str.strip()
                    if metric not in df.columns:
                        print(f"  [NO COL]  '{metric}' not in {fname} | cols: {list(df.columns)}")
                        continue
                    x_col = df.columns[0]
                    plt.plot(df[x_col], df[metric],
                             marker='o', label=algo, color=colors[algo])
                    data_found = True
                except Exception as e:
                    print(f"  [ERROR]   {fname}: {e}")

            if data_found:
                plt.title(f"{scenario}: {metric} vs {param}", fontsize=14)
                plt.xlabel(param.capitalize(), fontsize=12)
                plt.ylabel(metric, fontsize=12)
                plt.legend(fontsize=11)
                plt.grid(True)
                plt.tight_layout()

                save_path = os.path.join(scenario_dir,
                                         f"{param}_{clean_name(metric)}.png")
                plt.savefig(save_path, dpi=150)
                print(f"[SAVED] {save_path}")
            else:
                print(f"[SKIP]  {scenario} | {param} | {metric}")

            plt.close()

print("\nDone! Check the 'plots/' folder.")