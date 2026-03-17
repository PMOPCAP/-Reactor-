new Vue({
    el: '#app',
    data: {
        isLoggedIn: false,
        showRegister: false,
        authMode: '',
        serverUrl: 'ws://127.0.0.1:8080',
        connectionStatus: 'disconnected',
        lastError: '',
        username: '',
        password: '',
        newUsername: '',
        newPassword: '',
        messageInput: '',
        messages: [],
        onlineUsers: [],
        onlineCount: 0,
        ws: null
    },
    computed: {
        connectionStatusText() {
            switch (this.connectionStatus) {
                case 'connected': return '已连接';
                case 'connecting': return '连接中...';
                case 'error': return '连接出错';
                default: return '未连接';
            }
        }
    },
    mounted() {
        const savedUsername = localStorage.getItem('username');
        const savedPassword = localStorage.getItem('password');
        const savedServerUrl = localStorage.getItem('serverUrl');
        if (savedServerUrl) {
            this.serverUrl = savedServerUrl;
        }
        if (savedUsername && savedPassword) {
            this.username = savedUsername;
            this.password = savedPassword;
            this.authMode = 'login';
            this.initWebSocket();
        }
    },
    methods: {
        login() {
            if (!this.serverUrl) {
                alert('请先填写服务器地址');
                return;
            }
            if (!this.username || !this.password) {
                alert('请填写用户名和密码');
                return;
            }
            console.log('登录: username=' + this.username + ', password=' + this.password);
            localStorage.setItem('username', this.username);
            localStorage.setItem('password', this.password);
            localStorage.setItem('serverUrl', this.serverUrl);
            this.authMode = 'login';
            this.initWebSocket();
        },
        register() {
            if (!this.serverUrl) {
                alert('请先填写服务器地址');
                return;
            }
            if (!this.newUsername || !this.newPassword) {
                alert('请填写用户名和密码');
                return;
            }
            console.log('注册: username=' + this.newUsername + ', password=' + this.newPassword);
            this.username = this.newUsername;
            this.password = this.newPassword;
            localStorage.setItem('username', this.username);
            localStorage.setItem('password', this.password);
            localStorage.setItem('serverUrl', this.serverUrl);
            this.showRegister = false;
            this.authMode = 'register';
            this.initWebSocket();
        },
        logout() {
            localStorage.removeItem('username');
            localStorage.removeItem('password');
            this.isLoggedIn = false;
            this.username = '';
            this.password = '';
            this.messages = [];
            this.onlineUsers = [];
            if (this.ws) {
                this.ws.close();
                this.ws = null;
            }
        },
        initWebSocket() {
            this.lastError = '';
            this.connectionStatus = 'connecting';

            try {
                this.ws = new WebSocket(this.serverUrl);

                this.ws.onopen = () => {
                    console.log('WebSocket connected');
                    this.connectionStatus = 'connected';
                    if (this.authMode === 'login') {
                        this.ws.send(JSON.stringify({
                            type: 'login',
                            username: this.username,
                            password: this.password
                        }));
                    } else if (this.authMode === 'register') {
                        this.ws.send(JSON.stringify({
                            type: 'register',
                            username: this.username,
                            password: this.password
                        }));
                    }
                };

                this.ws.onmessage = (event) => {
                    console.log('收到消息:', event.data);
                    try {
                        const message = JSON.parse(event.data);
                        switch (message.type) {
                            case 'loginResult':
                                if (message.success === true || message.success === 'true') {
                                    this.isLoggedIn = true;
                                    if (message.onlineCount) {
                                        this.onlineCount = message.onlineCount;
                                    }
                                } else {
                                    alert(message.reason || '登录失败');
                                }
                                break;
                            case 'registerResult':
                                if (message.success === true || message.success === 'true') {
                                    this.isLoggedIn = true;
                                } else {
                                    alert(message.reason || '注册失败');
                                }
                                break;
                            case 'message':
                                this.messages.push({
                                    content: message.content,
                                    sender: message.sender,
                                    time: new Date().toLocaleTimeString(),
                                    isSystem: false
                                });
                                this.$nextTick(() => {
                                    const messagesContainer = this.$refs.messages;
                                    if (messagesContainer) {
                                        messagesContainer.scrollTop = messagesContainer.scrollHeight;
                                    }
                                });
                                break;
                            case 'system':
                                this.messages.push({
                                    content: message.content,
                                    sender: '系统',
                                    time: new Date().toLocaleTimeString(),
                                    isSystem: true
                                });
                                if (message.onlineCount !== undefined) {
                                    this.onlineCount = message.onlineCount;
                                }
                                this.$nextTick(() => {
                                    const messagesContainer = this.$refs.messages;
                                    if (messagesContainer) {
                                        messagesContainer.scrollTop = messagesContainer.scrollHeight;
                                    }
                                });
                                break;
                            case 'onlineUsers':
                                this.onlineUsers = message.users;
                                break;
                            case 'userJoined':
                                this.messages.push({
                                    content: message.username + ' 加入了聊天室',
                                    sender: '系统',
                                    time: new Date().toLocaleTimeString()
                                });
                                this.onlineUsers = message.users;
                                break;
                            case 'userLeft':
                                this.messages.push({
                                    content: message.username + ' 离开了聊天室',
                                    sender: '系统',
                                    time: new Date().toLocaleTimeString()
                                });
                                this.onlineUsers = message.users;
                                break;
                        }
                    } catch (e) {
                        console.error('Error parsing WebSocket message:', e);
                    }
                };

                this.ws.onclose = () => {
                    console.log('WebSocket disconnected');
                    if (!this.isLoggedIn) {
                        this.connectionStatus = 'disconnected';
                    }
                };

                this.ws.onerror = (error) => {
                    console.error('WebSocket error:', error);
                    this.connectionStatus = 'error';
                    this.lastError = '无法连接服务器，请检查服务器是否启动以及地址是否正确';
                    alert(this.lastError);
                };
            } catch (e) {
                console.error('WebSocket creation error:', e);
                alert('WebSocket创建失败: ' + e);
            }
        },
        sendMessage() {
            if (this.messageInput.trim() && this.ws && this.ws.readyState === WebSocket.OPEN) {
                const message = {
                    type: 'message',
                    content: this.messageInput,
                    sender: this.username
                };
                this.ws.send(JSON.stringify(message));
                this.messageInput = '';
            }
        }
    }
});
