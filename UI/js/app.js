import * as THREE from 'three';
import { OrbitControls } from 'three/addons/controls/OrbitControls.js';
import { HandModel } from './handModel.js?v=7.1';

/**
 * Main Application Module
 */
class App {
    constructor() {
        this.container = document.getElementById('canvas-container');
        this.loadingOverlay = document.getElementById('loadingOverlay');
        this.stateBadge = document.getElementById('stateBadge');

        // Buttons
        this.btnRelax = document.getElementById('btnRelax');
        this.btnFist = document.getElementById('btnFist');
        this.btnOpen = document.getElementById('btnOpen');
        this.buttons = [this.btnRelax, this.btnFist, this.btnOpen];

        // Web Serial MCU elements
        this.btnSerialConnect = document.getElementById('btnSerialConnect');
        this.mcuTitle = document.getElementById('mcuTitle');
        this.mcuDesc = document.getElementById('mcuDesc');
        this.mcuIcon = document.getElementById('mcuIcon');
        this.serialPort = null;
        this.serialReader = null;
        this.serialKeepReading = false;

        // Dual-channel real-time RMS monitor elements
        this.rms1ValueEl = document.getElementById('rms1Value');
        this.rms2ValueEl = document.getElementById('rms2Value');
        this.rms1PeakEl = document.getElementById('rms1Peak');
        this.rms2PeakEl = document.getElementById('rms2Peak');
        this.rms1BarEl = document.getElementById('rms1Bar');
        this.rms2BarEl = document.getElementById('rms2Bar');
        this.rms1ChartEl = document.getElementById('rms1Chart');
        this.rms2ChartEl = document.getElementById('rms2Chart');
        this.btnResetPeak = document.getElementById('btnResetPeak');
        this.rmsHistory1 = [];
        this.rmsHistory2 = [];
        this.rmsMaxHistory = 100;
        this.rms1Peak = 0;
        this.rms2Peak = 0;
        this.rmsScaleMax = 80;
        this.requestedJsonFallback = false;

        this.clock = new THREE.Clock();
        this.handModel = new HandModel();

        this.initThree();
        this.initLights();
        this.initEnvironment();
        this.initEvents();
        this.loadModel();
        this.animate();
    }

    /**
     * Khởi tạo Three.js Scene, Camera, Renderer, OrbitControls
     */
    initThree() {
        // Scene
        this.scene = new THREE.Scene();
        this.scene.fog = new THREE.FogExp2(0x080c14, 0.08);

        // Camera (Góc nhìn 3/4 công nghệ để thấy rõ chiều sâu của các đốt ngón tay)
        const aspect = window.innerWidth / window.innerHeight;
        this.camera = new THREE.PerspectiveCamera(38, aspect, 0.1, 50);
        this.camera.position.set(0.85, 0.40, 2.7);

        // Renderer
        this.renderer = new THREE.WebGLRenderer({ antialias: true, alpha: true });
        this.renderer.setSize(window.innerWidth, window.innerHeight);
        this.renderer.setPixelRatio(Math.min(window.devicePixelRatio, 2));
        this.renderer.shadowMap.enabled = true;
        this.renderer.shadowMap.type = THREE.PCFSoftShadowMap;
        this.renderer.toneMapping = THREE.ACESFilmicToneMapping;
        this.renderer.toneMappingExposure = 1.15;
        this.container.appendChild(this.renderer.domElement);

        // OrbitControls
        this.controls = new OrbitControls(this.camera, this.renderer.domElement);
        this.controls.enableDamping = true;
        this.controls.dampingFactor = 0.05;
        this.controls.maxDistance = 6.0;
        this.controls.minDistance = 1.0;
        this.controls.target.set(0, 0.15, 0);
        this.controls.update();
    }

    /**
     * Thiết lập ánh sáng studio công nghệ cao (Key light, Fill light, Rim light)
     */
    initLights() {
        // Ánh sáng môi trường
        const ambientLight = new THREE.AmbientLight(0xffffff, 1.2);
        this.scene.add(ambientLight);

        // Nguồn sáng chính (Key Light)
        const mainLight = new THREE.DirectionalLight(0xfff5ea, 2.8);
        mainLight.position.set(2.5, 4.0, 3.0);
        mainLight.castShadow = true;
        mainLight.shadow.mapSize.width = 1024;
        mainLight.shadow.mapSize.height = 1024;
        mainLight.shadow.bias = -0.0005;
        this.scene.add(mainLight);

        // Nguồn sáng phụ (Fill Light mềm)
        const fillLight = new THREE.DirectionalLight(0x94a3b8, 1.0);
        fillLight.position.set(-2.5, 1.0, 2.0);
        this.scene.add(fillLight);

        // Nguồn sáng viền công nghệ (Rim / Accent Light màu xanh cyan)
        const rimLight = new THREE.DirectionalLight(0x38bdf8, 3.2);
        rimLight.position.set(0, 3.0, -3.5);
        this.scene.add(rimLight);
    }

    /**
     * Tạo bục tròn và lưới tọa độ mờ bên dưới
     */
    initEnvironment() {
        // Lưới tọa độ phong cách công nghệ
        const grid = new THREE.GridHelper(5, 20, 0x1e293b, 0x0f172a);
        grid.position.y = -1.0;
        this.scene.add(grid);

        // Bục tròn kim loại mờ
        const pedestalGeo = new THREE.CylinderGeometry(0.8, 0.9, 0.04, 32);
        const pedestalMat = new THREE.MeshStandardMaterial({
            color: 0x111827,
            roughness: 0.6,
            metalness: 0.4
        });
        const pedestal = new THREE.Mesh(pedestalGeo, pedestalMat);
        pedestal.position.y = -1.02;
        pedestal.receiveShadow = true;
        this.scene.add(pedestal);
    }

    /**
     * Tải mô hình 3D bàn tay
     */
    loadModel() {
        this.handModel.load(
            this.scene,
            (xhr) => {
                // Đang tải...
            },
            () => {
                // Hoàn tất tải
                if (this.loadingOverlay) {
                    this.loadingOverlay.classList.add('hidden');
                }
                
                // Kiểm tra URL param (ví dụ: ?pose=fist hoặc ?pose=open)
                const urlParams = new URLSearchParams(window.location.search);
                const initialPose = urlParams.get('pose') || 'relax';
                this.switchPose(initialPose, true);
            },
            (error) => {
                if (this.loadingOverlay) {
                    this.loadingOverlay.innerHTML = `
                        <p style="color:#ef4444; font-weight:bold;">Không thể tải mô hình 3D</p>
                        <p style="color:#94a3b8; font-size:12px;">Vui lòng kiểm tra file assets/hand_base.fbx</p>
                    `;
                }
            }
        );
    }

    /**
     * Chuyển đổi trạng thái bàn tay
     */
    switchPose(poseName, immediate = false) {
        if (!this.handModel.isLoaded) return;
        this.handModel.setPose(poseName, immediate);
        this.updateUI(poseName);
    }

    /**
     * Cập nhật giao diện (Nút active và Badge trạng thái)
     */
    updateUI(poseName) {
        // Cập nhật nút bấm
        this.buttons.forEach((btn) => {
            if (btn.dataset.pose === poseName) {
                btn.classList.add('active');
            } else {
                btn.classList.remove('active');
            }
        });

        // Cập nhật Badge trên cùng
        const info = this.handModel.getPoseInfo(poseName);
        if (info && this.stateBadge) {
            this.stateBadge.className = `current-state-badge ${info.badgeClass}`;
            const iconEl = this.stateBadge.querySelector('.badge-icon');
            const labelEl = this.stateBadge.querySelector('.badge-label');
            if (iconEl) iconEl.textContent = info.icon;
            if (labelEl) labelEl.textContent = `${info.name} (${poseName.toUpperCase()})`;
        }
    }

    /**
     * Đăng ký sự kiện Click và Phím tắt
     */
    initEvents() {
        // Click 3 nút bấm
        this.buttons.forEach((btn) => {
            btn.addEventListener('click', () => {
                const pose = btn.dataset.pose;
                this.switchPose(pose);
            });
        });

        // Phím tắt bàn phím: 1 -> Thả lỏng, 2 -> Nắm chặt, 3 -> Xòe tay
        window.addEventListener('keydown', (e) => {
            if (e.key === '1') {
                this.switchPose('relax');
            } else if (e.key === '2') {
                this.switchPose('fist');
            } else if (e.key === '3') {
                this.switchPose('open');
            }
        });

        // Kết nối ESP32-S3 qua Web Serial API
        if (this.btnSerialConnect) {
            this.btnSerialConnect.addEventListener('click', () => {
                if (this.serialPort) {
                    this.disconnectSerial();
                } else {
                    this.connectSerial();
                }
            });
        }

        if (this.btnResetPeak) {
            this.btnResetPeak.addEventListener('click', () => {
                this.rms1Peak = 0;
                this.rms2Peak = 0;
                this.rmsHistory1 = [];
                this.rmsHistory2 = [];
                this.updateRmsUI(0, 0);
            });
        }

        // Tự động điều chỉnh khi thay đổi kích thước cửa sổ
        window.addEventListener('resize', () => {
            this.camera.aspect = window.innerWidth / window.innerHeight;
            this.camera.updateProjectionMatrix();
            this.renderer.setSize(window.innerWidth, window.innerHeight);
            this.renderer.setPixelRatio(Math.min(window.devicePixelRatio, 2));
        });
    }

    /**
     * Kết nối ESP32-S3 qua Web Serial API (115200 baud)
     */
    async connectSerial() {
        if (!('serial' in navigator)) {
            if (this.mcuDesc) {
                this.mcuDesc.textContent = 'Trình duyệt không hỗ trợ Web Serial API. Vui lòng dùng Chrome hoặc Edge.';
            }
            return;
        }
        try {
            this.serialPort = await navigator.serial.requestPort();
            await this.serialPort.open({ baudRate: 115200 });
            this.serialKeepReading = true;
            this.requestedJsonFallback = false;
            if (this.btnSerialConnect) {
                this.btnSerialConnect.textContent = '🔌 Ngắt kết nối ESP32-S3';
                this.btnSerialConnect.classList.add('connected');
            }
            if (this.mcuIcon) this.mcuIcon.textContent = '🟢';
            if (this.mcuTitle) this.mcuTitle.textContent = 'ESP32-S3 Đang Kết Nối';
            if (this.mcuDesc) this.mcuDesc.textContent = 'Đang nhận dự đoán TinyML realtime @ 115200 baud...';
            this.readSerialLoop();
        } catch (err) {
            this.serialPort = null;
            if (this.mcuDesc && err && err.name !== 'NotFoundError') {
                this.mcuDesc.textContent = `Lỗi kết nối Serial: ${err.message}`;
            }
        }
    }

    async disconnectSerial() {
        this.serialKeepReading = false;
        try {
            if (this.serialReader) {
                await this.serialReader.cancel();
                this.serialReader = null;
            }
            if (this.serialPort) {
                await this.serialPort.close();
                this.serialPort = null;
            }
        } catch (e) {
            // Ignore close errors
        }
        if (this.btnSerialConnect) {
            this.btnSerialConnect.textContent = '🔌 Kết nối ESP32-S3 (Serial)';
            this.btnSerialConnect.classList.remove('connected');
        }
        if (this.mcuIcon) this.mcuIcon.textContent = '⚡';
        if (this.mcuTitle) this.mcuTitle.textContent = 'Chế độ Demo (Software)';
        if (this.mcuDesc) this.mcuDesc.textContent = 'Đã ngắt kết nối. Có thể dùng phím 1, 2, 3 hoặc kết nối lại.';
    }

    async readSerialLoop() {
        const decoder = new TextDecoderStream();
        const inputDone = this.serialPort.readable.pipeTo(decoder.writable);
        this.serialReader = decoder.readable.getReader();
        let buffer = '';

        try {
            while (this.serialKeepReading) {
                const { value, done } = await this.serialReader.read();
                if (done) break;
                if (value) {
                    buffer += value;
                    const lines = buffer.split(/\r?\n/);
                    buffer = lines.pop() || '';
                    for (const rawLine of lines) {
                        this.handleSerialLine(rawLine.trim());
                    }
                }
            }
        } catch (err) {
            if (this.serialKeepReading && this.mcuDesc) {
                this.mcuDesc.textContent = `Mất kết nối Serial: ${err.message}`;
            }
        } finally {
            try {
                this.serialReader.releaseLock();
            } catch (e) {}
            await inputDone.catch(() => {});
            if (this.serialPort) {
                await this.disconnectSerial();
            }
        }
    }

    handleSerialLine(line) {
        if (!line) return;
        let gesture = null;
        let conf = null;
        let rms1 = null;
        let rms2 = null;

        if (line.startsWith('CMD,')) {
            const parts = line.split(',');
            if (parts.length >= 3) {
                gesture = parts[1].trim().toUpperCase();
                conf = parseFloat(parts[2]);
            }
            // Extended format: CMD,<GESTURE>,<CONF>,<POS>,<ACT1>,<ACT2>,<RMS1>,<RMS2>,ACCEPT
            if (parts.length >= 9) {
                const v1 = parseFloat(parts[6]);
                const v2 = parseFloat(parts[7]);
                if (Number.isFinite(v1) && Number.isFinite(v2)) {
                    rms1 = v1;
                    rms2 = v2;
                }
            } else if (!this.requestedJsonFallback) {
                // Old firmware without RMS in CMD: switch board stream to JSON mode which includes rms1/rms2
                this.requestedJsonFallback = true;
                this.sendSerialCommand('FMT,JSON');
            }
        } else if (line.startsWith('{')) {
            try {
                const data = JSON.parse(line);
                if (data.type === 'telemetry') {
                    if (data.intent) gesture = String(data.intent).toUpperCase();
                    if (data.conf !== undefined) conf = Number(data.conf);
                    if (Number.isFinite(Number(data.rms1)) && Number.isFinite(Number(data.rms2))) {
                        rms1 = Number(data.rms1);
                        rms2 = Number(data.rms2);
                    }
                }
            } catch (e) {}
        }

        if (rms1 !== null && rms2 !== null) {
            this.updateRmsUI(rms1, rms2);
        }

        if (!gesture) return;
        const poseMap = { REST: 'relax', CLOSE: 'fist', OPEN: 'open' };
        const pose = poseMap[gesture];
        if (pose) {
            this.switchPose(pose);
            if (this.mcuDesc) {
                const confPct = Number.isFinite(conf) ? `${Math.round(conf * 100)}%` : '--';
                this.mcuDesc.textContent = `ESP32-S3 TinyML: ${gesture} (Độ tin cậy: ${confPct})`;
            }
        }
    }

    async sendSerialCommand(cmd) {
        if (!this.serialPort || !this.serialPort.writable) return;
        try {
            const writer = this.serialPort.writable.getWriter();
            await writer.write(new TextEncoder().encode(`${cmd}\n`));
            writer.releaseLock();
        } catch (e) {}
    }

    updateRmsUI(rms1, rms2) {
        if (rms1 > this.rms1Peak) this.rms1Peak = rms1;
        if (rms2 > this.rms2Peak) this.rms2Peak = rms2;

        const maxObserved = Math.max(this.rms1Peak, this.rms2Peak, 80);
        this.rmsScaleMax = Math.ceil(maxObserved / 20) * 20;

        if (this.rms1ValueEl) this.rms1ValueEl.textContent = rms1.toFixed(1);
        if (this.rms2ValueEl) this.rms2ValueEl.textContent = rms2.toFixed(1);
        if (this.rms1PeakEl) this.rms1PeakEl.textContent = `Max: ${this.rms1Peak.toFixed(1)}`;
        if (this.rms2PeakEl) this.rms2PeakEl.textContent = `Max: ${this.rms2Peak.toFixed(1)}`;

        if (this.rms1BarEl) {
            this.rms1BarEl.style.width = `${Math.min(100, (rms1 / this.rmsScaleMax) * 100)}%`;
        }
        if (this.rms2BarEl) {
            this.rms2BarEl.style.width = `${Math.min(100, (rms2 / this.rmsScaleMax) * 100)}%`;
        }

        this.rmsHistory1.push(rms1);
        this.rmsHistory2.push(rms2);
        if (this.rmsHistory1.length > this.rmsMaxHistory) this.rmsHistory1.shift();
        if (this.rmsHistory2.length > this.rmsMaxHistory) this.rmsHistory2.shift();

        this.drawRmsChart(this.rms1ChartEl, this.rmsHistory1, '#f59e0b', 'rgba(245, 158, 11, 0.16)');
        this.drawRmsChart(this.rms2ChartEl, this.rmsHistory2, '#10b981', 'rgba(16, 185, 129, 0.16)');
    }

    drawRmsChart(canvas, data, strokeColor, fillColor) {
        if (!canvas) return;
        const ctx = canvas.getContext('2d');
        const w = canvas.width;
        const h = canvas.height;
        ctx.clearRect(0, 0, w, h);

        // Subtle horizontal grid lines
        ctx.strokeStyle = 'rgba(148, 163, 184, 0.12)';
        ctx.lineWidth = 1;
        for (let i = 1; i <= 2; i++) {
            const gy = Math.round((h * i) / 3) + 0.5;
            ctx.beginPath();
            ctx.moveTo(0, gy);
            ctx.lineTo(w, gy);
            ctx.stroke();
        }

        if (data.length < 2) return;
        const maxVal = Math.max(this.rmsScaleMax, 60);
        const stepX = w / (this.rmsMaxHistory - 1);

        ctx.beginPath();
        data.forEach((val, idx) => {
            const x = idx * stepX;
            const y = h - Math.min(1, Math.max(0, val / maxVal)) * (h - 8) - 4;
            if (idx === 0) ctx.moveTo(x, y);
            else ctx.lineTo(x, y);
        });
        ctx.strokeStyle = strokeColor;
        ctx.lineWidth = 2;
        ctx.stroke();

        // Fill under curve
        const lastX = (data.length - 1) * stepX;
        ctx.lineTo(lastX, h);
        ctx.lineTo(0, h);
        ctx.closePath();
        ctx.fillStyle = fillColor;
        ctx.fill();
    }

    /**
     * Vòng lặp Render (60fps)
     */
    animate() {
        requestAnimationFrame(() => this.animate());

        const delta = this.clock.getDelta();

        // Cập nhật chuyển động ngón tay
        this.handModel.update(delta);

        // Cập nhật điều khiển chuột
        this.controls.update();

        // Render ra màn hình
        this.renderer.render(this.scene, this.camera);
    }
}

// Khởi chạy ứng dụng khi DOM sẵn sàng
window.addEventListener('DOMContentLoaded', () => {
    window.app = new App();
});
