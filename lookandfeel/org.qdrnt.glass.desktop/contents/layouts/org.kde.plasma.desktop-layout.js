// qdrnt Glass: a slim floating top bar and a floating dock.
// The wallpaper is left alone: the theme adapts to it, not the other way round.

const gu = gridUnit;

// top bar: app menu on the left, clock in the middle, tray on the right
const bar = new Panel;
bar.location = "top";
bar.height = Math.round(gu * 1.8);
bar.floating = true;
bar.opacity = "translucent"; // the default turns solid when a window comes near
bar.addWidget("org.kde.plasma.appmenu");
bar.addWidget("org.kde.plasma.panelspacer");
bar.addWidget("org.kde.plasma.digitalclock");
bar.addWidget("org.kde.plasma.panelspacer");
bar.addWidget("org.kde.plasma.systemtray");

// dock: the launcher and the apps, icons only, sized to its contents, centred
const dock = new Panel;
dock.location = "bottom";
dock.height = Math.round(gu * 3.2);
dock.floating = true;
dock.opacity = "translucent"; // the default turns solid when a window comes near
dock.lengthMode = "fit";
dock.alignment = "center";
dock.hiding = "dodgewindows";
dock.addWidget("org.kde.plasma.kickoff");
const tasks = dock.addWidget("org.kde.plasma.icontasks");
tasks.currentConfigGroup = ["General"];
tasks.writeConfig("launchers", [
    "preferred://filemanager",
    "preferred://browser",
    // an app that is not installed would show as an empty icon
    ...["org.kde.konsole.desktop", "systemsettings.desktop"]
        .filter(id => applicationExists(id))
        .map(id => "applications:" + id),
]);
