import matplotlib.pyplot as plt
import numpy as np

packet_bits = 1024 * 8
interval = 1


def get_throughput(tracefile):

    times=[]
    thr=[]

    start=0
    count=0

    with open(tracefile) as f:

        for line in f:

            parts=line.split()

            if len(parts)<2:
                continue

            if parts[0]!="r":
                continue

            t=float(parts[1])

            if t-start<=interval:
                count+=1
            else:
                throughput=(count*packet_bits)/1e6
                times.append(start)
                thr.append(throughput)

                start+=interval
                count=1

    return times,thr


def smooth(data,window=10):
    return np.convolve(data,np.ones(window)/window,mode='same')


t1,reno = get_throughput("friendliness.tr")
t2,renoj = get_throughput("friendlinessJ.tr")

reno_s = smooth(reno,10)
renoj_s = smooth(renoj,10)

plt.figure(figsize=(7,5))

plt.plot(t1,reno_s,color="green",label="throughput-Reno")
plt.plot(t2,renoj_s,color="red",label="throughput-Reno-J")

plt.xlabel("time/s")
plt.ylabel("throughput/kbps")
plt.title("Friendliness")

plt.legend()
plt.grid(True)

plt.show()