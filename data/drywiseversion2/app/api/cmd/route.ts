import { NextResponse } from "next/server";
import { timingSafeEqual } from "node:crypto";

export const dynamic = "force-dynamic";

// ส่งคำสั่งไปที่ gateway ผ่าน NETPIE (REST: PUT /v2/device/message?topic=...)
//   target "gateway" -> topic "cmd"  (gateway รันเอง)
//   target "node"    -> topic "node" (gateway ส่งต่อให้ node ทาง ESP-NOW)
// ผลของคำสั่งจะกลับมาทาง Shadow: reply_id / reply_from / reply_cmd / reply (หน้าเว็บดึงอยู่แล้ว)
const NETPIE_MSG_URL = "https://api.netpie.io/v2/device/message";

type Target = "gateway" | "node";
const TOPIC: Record<Target, string> = { gateway: "cmd", node: "node" };

// รายการคำสั่งที่อนุญาต (ไม่ปล่อยข้อความอิสระไปถึงบอร์ด)
// firmware ตรวจช่วงค่าของ fake เองอีกชั้น (เช่น rh ต้อง 0-100, hour ต้อง 0-23:59)
const NUM = "-?\\d+(?:\\.\\d+)?";
const FAKE_VAL = `(?:-|${NUM}|\\d{1,2}:\\d{2})`;         // เลข | "-" (ใช้ค่าจริง) | ชั่วโมง:นาที เช่น 16:30
const FAKE_KEY = "(?:dp1h|dp3h|rh|t|hour)";
const FAKE_TOKEN = `(?:${FAKE_KEY}=)?${FAKE_VAL}`;           // "-1.5" หรือ "rh=90"
const CMD_MAX = 63;                                            // CMD_TEXT_MAX (64) ของ firmware รวม \0

const RULES: Record<Target, RegExp[]> = {
  gateway: [
    /^(sun|open|shade|close|auto|estop|stop|release|rack|status)$/,
    /^sync (sun|shade)$/,
    /^jog (sun|shade) \d{2,4}$/,
    /^(scan|lux|ai|info|help|reboot)$/,
    /^discord(?: test)?$/,
    /^fake off$/,
    new RegExp(`^fake ${FAKE_TOKEN}(?: ${FAKE_TOKEN}){0,4}$`),   // 1-5 ค่า ทั้งแบบเรียงตำแหน่งและแบบใส่ชื่อ
  ],
  node: [/^(t|p|r|s|x|info|help|reboot)$/, /^c\d+(?:\.\d+)?$/],
};

function bad(message: string, status: number) {
  return NextResponse.json({ error: message }, { status });
}

function pinOk(given: string | null, expected: string): boolean {
  if (!given) return false;
  const a = Buffer.from(given);
  const b = Buffer.from(expected);
  return a.length === b.length && timingSafeEqual(a, b);
}

export async function POST(req: Request) {
  const id = process.env.NETPIE_CLIENT_ID;
  const token = process.env.NETPIE_TOKEN;
  if (!id || !token) {
    return bad("ยังไม่ได้ตั้ง NETPIE_CLIENT_ID / NETPIE_TOKEN ใน .env.local", 500);
  }

  // ถ้า deploy ขึ้น Vercel ต้องมี CMD_PIN เสมอ ไม่งั้นใครมีลิงก์ก็สั่งราวได้
  const pin = process.env.CMD_PIN;
  if (!pin && process.env.VERCEL) {
    return bad("ต้องตั้ง CMD_PIN ใน Environment Variables ก่อนใช้คำสั่งบน Vercel", 500);
  }
  if (pin && !pinOk(req.headers.get("x-cmd-pin"), pin)) {
    return bad("PIN ไม่ถูกต้อง", 401);
  }

  let target: Target = "gateway";
  let cmd = "";
  try {
    const body = (await req.json()) as { target?: unknown; cmd?: unknown };
    if (body.target === "node") target = "node";
    else if (body.target !== undefined && body.target !== "gateway") {
      return bad("target ต้องเป็น gateway หรือ node", 400);
    }
    cmd = typeof body.cmd === "string" ? body.cmd : "";
  } catch {
    return bad("body ต้องเป็น JSON", 400);
  }

  cmd = cmd.trim().toLowerCase().replace(/\s+/g, " ");
  if (cmd.length > CMD_MAX) return bad(`คำสั่งยาวเกิน ${CMD_MAX} ตัวอักษร`, 400);
  if (!RULES[target].some((re) => re.test(cmd))) {
    return bad(`คำสั่งไม่ได้รับอนุญาตสำหรับ ${target}: ${cmd || "(ว่าง)"}`, 400);
  }

  try {
    const res = await fetch(`${NETPIE_MSG_URL}?topic=${TOPIC[target]}`, {
      method: "PUT",
      headers: {
        Authorization: `Device ${id}:${token}`,
        "Content-Type": "text/plain",
      },
      body: cmd,
      cache: "no-store",
    });
    if (!res.ok) return bad(`NETPIE ตอบ ${res.status}`, 502);
    return NextResponse.json({ ok: true, target, cmd });
  } catch {
    return bad("เชื่อมต่อ NETPIE ไม่ได้", 502);
  }
}