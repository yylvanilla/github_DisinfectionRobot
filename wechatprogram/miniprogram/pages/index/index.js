Page({
  data: {
    videoSrc: '', // 初始为空，不再直接使用 URL
    sensorData: '加载中...',
    dataTimer: null,  // 传感器数据定时器
    videoTimer: null  // 视频帧定时器
  },

  onLoad() {
    // 1. 每 1000 毫秒获取一次传感器数据
    this.data.dataTimer = setInterval(() => {
      this.fetchData();
    }, 1000);

    // 2. 【核心修改】每 150 毫秒抓取一帧图片 (相当于约 6-7 帧的视频)
    this.data.videoTimer = setInterval(() => {
      this.fetchVideoFrame();
    }, 150); 
  },

  onUnload() {
    // 退出时清理定时器
    if (this.data.dataTimer) clearInterval(this.data.dataTimer);
    if (this.data.videoTimer) clearInterval(this.data.videoTimer);
  },

  // 获取传感器数据 (保持不变)
  fetchData() {
    wx.request({
      url: 'http://192.168.4.1/data',
      method: 'GET',
      success: (res) => {
        this.setData({ sensorData: res.data });
      }
    });
  },

  // 【新增函数】抓取单帧图片，并转为 Base64 防闪烁显示
  fetchVideoFrame() {
    wx.request({
      url: 'http://192.168.4.1/capture',
      method: 'GET',
      responseType: 'arraybuffer', // 必须指定接收二进制流
      success: (res) => {
        // 将二进制图片数据转换为 Base64 编码
        const base64 = wx.arrayBufferToBase64(res.data);
        // 更新到页面的 image 标签上
        this.setData({
          videoSrc: 'data:image/jpeg;base64,' + base64
        });
      },
      fail: (err) => {
        // 请求失败时不打印错误，防止刷屏
      }
    });
  },

  // 遥控指令 (保持不变)
  sendCmd(cmdStr) {
    wx.request({
      url: 'http://192.168.4.1/action?cmd=' + cmdStr,
      method: 'GET'
    });
  },

  cmdForward()  { this.sendCmd('F'); },
  cmdBackward() { this.sendCmd('B'); },
  cmdLeft()     { this.sendCmd('L'); },
  cmdRight()    { this.sendCmd('R'); },
  cmdStop()     { this.sendCmd('S'); }
})