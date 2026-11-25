% Time points (s) and distances (cm). The repeated times create instant jumps.
t = [0  2  8  11 14 14   15 15  20];
d = [50 50 5  5  40 0    0  40  40];

ds = Simulink.SimulationData.Dataset;
ds = ds.addElement(timeseries(uint16(d'), t', Name="dist_cm"), "dist_cm");
save(fullfile(currentProject().RootFolder,"data","scenarios.mat"), "ds");
plot(t, d, "-o"); grid on; xlabel("time [s]"); ylabel("dist\_cm");
