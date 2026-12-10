function send(key, value) {
    var controls = player.pluginControls
    controls[key] = value
    player.pluginControls = controls
}
