// ตรงกับ JSON ที่ gateway ส่งขึ้น NETPIE shadow (field ที่ยังไม่มีเป็น optional)
export type Reading = {
  node_id: string;
  seq: number;
  w_g: number; // น้ำหนัก (g), -1 = ไม่มี HX711
  cloth?: boolean; // true = มีผ้าบนราว
  t_c: number; // อุณหภูมิ (°C)
  rh: number; // ความชื้น (%)
  lux?: number; // ความสว่าง (lux) จาก BH1750
  rain_raw?: number; // เซนเซอร์ฝน ค่าดิบ 0-4095 (ยิ่งต่ำยิ่งเปียก)
  lost?: number; // แพ็กเก็ตที่หายระหว่าง node -> gateway (นับจากช่องว่างของ seq)
  pressure_hpa?: number;
  bmp_t_c?: number; // อุณหภูมิจาก BMP280 (°C)
  hist_min?: number; // นาทีของประวัติความกดที่สะสมแล้ว
  dp1h_hpa?: number; // ความกดเปลี่ยนใน 1 ชม. (มีเมื่อ hist_min >= 60)
  dp3h_hpa?: number; // ความกดเปลี่ยนใน 3 ชม. (มีเมื่อ hist_min >= 180)
  dp1h_ok?: boolean; // true = dp1h_hpa เป็นค่าสด (ไม่ใช่ค่าเก่าค้างใน Shadow)
  dp3h_ok?: boolean;
  rain?: boolean;
  p_rain?: number;
  rack_pos?: "sun" | "shade" | "moving" | "estop" | "unknown"; // gateway ส่งได้ทั้ง 5 ค่า
  rack_mode?: string; // auto / manual / estop
  ai_ready?: boolean;     // true = p_rain สด (false/ไม่มี = p_rain ใน Shadow อาจเป็นค่าเก่าค้าง ห้ามแสดง)
  ai_test?: boolean;      // true = ค่าจำลอง
  ai_us?: number;         // เวลาทำนาย (µs)
  shade_advice?: boolean; // ฝนจริงหรือ AI แนะนำให้อยู่ที่ร่ม
  reply?: string;
  reply_id?: number;
  reply_from?: string;
  reply_cmd?: string;
};

export type ApiResponse = {
  source: "netpie" | "mock";
  timestamp: number;
  data: Reading;
};