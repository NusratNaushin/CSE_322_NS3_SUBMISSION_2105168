import matplotlib.pyplot as plt

def load_file(file):
    t=[]
    thr=[]

    with open(file) as f:
        for line in f:
            if line.startswith("#"):
                continue

            a,b=line.split()
            t.append(float(a))
            thr.append(float(b))

    return t,thr


t1,thr1 = load_file("throughput-Reno.tr")
t2,thr2 = load_file("throughput-RenoJ.tr")

plt.figure(figsize=(6,4))

plt.plot(t1,thr1,label="Throughput Reno",color="red")
plt.plot(t2,thr2,label="Throughput RenoJ",color="green")

plt.xlabel("Time (s)")
plt.ylabel("Throughput (Kbps)")
plt.title("Comparison of Throughput")

plt.legend()
plt.grid()

plt.show()