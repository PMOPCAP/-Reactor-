class WebSocketClient {
    constructor(url) {
        this.url = url;
        this.socket = null;
        this.onMessage = null;
        this.onOpen = null;
        this.onClose = null;
        this.onError = null;
    }

    connect() {
        this.socket = new WebSocket(this.url);

        this.socket.onopen = () => {
            if (this.onOpen) {
                this.onOpen();
            }
        };

        this.socket.onmessage = (event) => {
            if (this.onMessage) {
                this.onMessage(event.data);
            }
        };

        this.socket.onclose = () => {
            if (this.onClose) {
                this.onClose();
            }
        };

        this.socket.onerror = (error) => {
            if (this.onError) {
                this.onError(error);
            }
        };
    }

    send(message) {
        if (this.socket && this.socket.readyState === WebSocket.OPEN) {
            this.socket.send(message);
            return true;
        }
        return false;
    }

    close() {
        if (this.socket) {
            this.socket.close();
        }
    }
}