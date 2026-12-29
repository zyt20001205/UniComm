(() => {
    const pending = new Map()
    let nextId = 0
    let ready = connect()

    function connect() {
        const socket = new WebSocket("ws://" + location.host + "/bridge")
        socket.onmessage = async ({data}) => {
            const {id, method, params, result, error} = JSON.parse(data)
            if (method !== undefined) {
                try {
                    if (typeof frontend[method] !== "function") throw new Error("Unknown frontend handler: " + method)
                    await frontend[method](...params)
                } catch (err) {
                    console.error(err)
                }
                return
            }

            const call = pending.get(id)
            if (!call) return
            pending.delete(id)
            if (error) call.reject(new Error(error.message))
            else call.resolve(result ?? undefined)
        }

        return new Promise(resolve => {
            socket.onopen = () => resolve(socket)
            socket.onclose = () => {
                ready = null
                resolve(socket) // Unblock callers if the handshake failed before open.
                for (const call of pending.values()) call.reject(new Error("Bridge disconnected"))
                pending.clear()
            }
        })
    }

    globalThis.backend = Object.create(null)
    globalThis.frontend = Object.create(null)
    for (const method of __NAMES__) {
        backend[method] = async (...params) => {
            const id = ++nextId
            const message = JSON.stringify({jsonrpc: "2.0", id, method, params})
            const socket = await (ready ??= connect())
            if (socket.readyState !== WebSocket.OPEN) throw new Error("Bridge disconnected")
            return new Promise((resolve, reject) => {
                socket.send(message)
                pending.set(id, {resolve, reject})
            })
        }
    }
})()
