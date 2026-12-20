function send(key, value) {
    var controls = Object.assign({}, player.pluginControls)
    controls[key] = value
    player.pluginControls = controls
}
