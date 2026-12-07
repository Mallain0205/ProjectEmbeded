"use client";

import { useEffect, useRef, useState } from "react";

export type ReplyInfo = { id: number; from: string; cmd: string; text: string };

type Target = "gateway" | "node";
type Entry = {
  key: number;
  at: number;
  target: Target;
  cmd: string;
  state: "wait" | "done" | "timeout" | "error";
  text: string;
};

type Quick = { label: string; cmd: string; confirm?: string };

const QUICK: Record<Target, Quick[]> = {
  gateway: [
    { label: "ออกไปตาก", cmd: "sun" },
    { label: "เข้าที่ร่ม", cmd: "shade" },
    { label: "อัตโนมัติ", cmd: "auto" },
    { label: "สถานะราว", cmd: "status" },
    { label: "info", cmd: "info" },
    { label: "ปล่อย e-stop", cmd: "release" },
    { label: "help", cmd: "help" },
    {
      label: "รีบูต",
      cmd: "reboot",
      confirm: "รีบูต gateway ใช่ไหม? (ตัวนับ lost จะรีเซ็ต)",
    },
  ],
  node: [
    { label: "t ไม่มีผ้า", cmd: "t" },
    { label: "p แขวนผ้าแล้ว", cmd: "p" },
    { label: "r ดูค่า", cmd: "r" },
    { label: "s สถิติ (~10 วิ)", cmd: "s" },
    { label: "info", cmd: "info" },
    { label: "help", cmd: "help" },
    { label: "x ล้างค่า", cmd: "x", confirm: "ล้างค่า baseline/signal ที่เก็บใน node?" },
    { label: "รีบูต", cmd: "reboot", confirm: "รีบูต node ใช่ไหม?" },
  ],
};

// รอคำตอบนานสุดก่อนขึ้นว่าไม่ได้รับ (node ช้ากว่า เพราะบางคำสั่งใช้ ~10 วินาที + ผ่านสองทอด)
const WAIT_MS: Record<Target, number> = { gateway: 15000, node: 30000 };
const PIN_KEY = "drywise_cmd_pin";

type Props = {
  reply: ReplyInfo | null;
  online: boolean;
  rackPos?: string;
  rackMode?: string;
};

export default function CommandConsole({ reply, online, rackPos, rackMode }: Props) {
  const [target, setTarget] = useState<Target>("gateway");
  const [input, setInput] = useState("");
  const [pin, setPin] = useState("");
  const [entries, setEntries] = useState<Entry[]>([]);
  const keyRef = useRef(0);
  const seenReply = useRef<number | undefined>(undefined);
  const logRef = useRef<HTMLDivElement>(null);

  useEffect(() => {
    try {
      setPin(localStorage.getItem(PIN_KEY) ?? "");
    } catch {
      /* ไม่มี localStorage ก็ข้าม */
    }
  }, []);

  function updatePin(v: string) {
    setPin(v);
    try {
      localStorage.setItem(PIN_KEY, v);
    } catch {
      /* ข้าม */
    }
  }

  // จับคู่คำตอบจาก Shadow กับคำสั่งที่รออยู่ (ตรง target + cmd) ถ้าไม่เจอเก็บเป็นรายการ "จากแหล่งอื่น"
  useEffect(() => {
    if (!reply) return;
    if (seenReply.current === undefined) {
      seenReply.current = reply.id; // คำตอบเก่าที่ค้างอยู่ใน Shadow ตอนเปิดหน้า ไม่แสดง
      return;
    }
    if (reply.id === seenReply.current) return;
    seenReply.current = reply.id;
    const from: Target = reply.from === "node" ? "node" : "gateway";
    setEntries((prev) => {
      const i = prev.findIndex(
        (e) => e.state === "wait" && e.target === from && e.cmd === reply.cmd,
      );
      if (i >= 0) {
        const next = [...prev];
        next[i] = { ...next[i], state: "done", text: reply.text };
        return next;
      }
      keyRef.current += 1;
      return [
        ...prev,
        {
          key: keyRef.current,
          at: Date.now(),
          target: from,
          cmd: `${reply.cmd} (จากแหล่งอื่น)`,
          state: "done" as const,
          text: reply.text,
        },
      ].slice(-40);
    });
  }, [reply]);

  // หมดเวลารอคำตอบ
  useEffect(() => {
    const t = setInterval(() => {
      const now = Date.now();
      setEntries((prev) =>
        prev.some((e) => e.state === "wait" && now - e.at > WAIT_MS[e.target])
          ? prev.map((e) =>
              e.state === "wait" && now - e.at > WAIT_MS[e.target]
                ? { ...e, state: "timeout" as const }
                : e,
            )
          : prev,
      );
    }, 1000);
    return () => clearInterval(t);
  }, []);

  useEffect(() => {
    logRef.current?.scrollTo({ top: logRef.current.scrollHeight });
  }, [entries]);

  async function send(raw: string, tgt: Target = target, confirmMsg?: string) {
    const cmd = raw.trim().toLowerCase().replace(/\s+/g, " ");
    if (!cmd) return;
    if (confirmMsg && !window.confirm(confirmMsg)) return;
    keyRef.current += 1;
    const key = keyRef.current;
    setEntries((p) =>
      [...p, { key, at: Date.now(), target: tgt, cmd, state: "wait" as const, text: "" }].slice(-40),
    );
    const fail = (msg: string) =>
      setEntries((p) =>
        p.map((e) => (e.key === key ? { ...e, state: "error" as const, text: msg } : e)),
      );
    try {
      const res = await fetch("/api/cmd", {
        method: "POST",
        headers: {
          "Content-Type": "application/json",
          ...(pin ? { "x-cmd-pin": pin } : {}),
        },
        body: JSON.stringify({ target: tgt, cmd }),
      });
      if (!res.ok) {
        const data = (await res.json().catch(() => ({}))) as { error?: string };
        fail(data.error ?? `HTTP ${res.status}`);
      }
    } catch {
      fail("ส่งไม่สำเร็จ (เชื่อมต่อเซิร์ฟเวอร์ไม่ได้)");
    }
  }

  const btn =
    "rounded-lg border border-line px-3 py-1.5 text-sm hover:bg-line/40 disabled:opacity-50";

  return (
    <section
      aria-label="คอนโซลสั่งงาน"
      className="mt-4 rounded-2xl border border-line bg-surface p-5 shadow-sm"
    >
      <div className="flex flex-wrap items-center justify-between gap-3">
        <div>
          <h2 className="text-base font-medium">คอนโซลสั่งงาน (แทน Serial Monitor)</h2>
          <p className="text-xs text-muted">
            ราว: <b>{rackPos ?? "—"}</b> · โหมด: <b>{rackMode ?? "—"}</b> · ผ่าน NETPIE
            ไป gateway (node: gateway ส่งต่อทาง ESP-NOW)
          </p>
        </div>
        <button
          onClick={() => send("estop", "gateway")}
          className="rounded-lg px-4 py-2 text-sm font-bold text-white"
          style={{ background: "#c62828" }}
        >
          E-STOP
        </button>
      </div>

      {!online && (
        <p className="mt-3 rounded-lg bg-warn-bg px-3 py-2 text-sm text-warn-fg">
          ตอนนี้ไม่มีข้อมูลสดจาก gateway คำสั่งอาจไม่ถึงบอร์ด
        </p>
      )}

      <div className="mt-4 flex flex-wrap items-center gap-2" role="tablist">
        {(["gateway", "node"] as Target[]).map((t) => (
          <button
            key={t}
            role="tab"
            aria-selected={target === t}
            onClick={() => setTarget(t)}
            className={`${btn} ${target === t ? "bg-line/60 font-semibold" : ""}`}
          >
            {t}
          </button>
        ))}
        <input
          type="password"
          value={pin}
          onChange={(e) => updatePin(e.target.value)}
          placeholder="PIN (ถ้าตั้ง CMD_PIN)"
          aria-label="PIN"
          className="ml-auto w-44 rounded-lg border border-line bg-transparent px-3 py-1.5 text-sm"
        />
      </div>

      <div className="mt-3 flex flex-wrap gap-2">
        {QUICK[target].map((q) => (
          <button key={q.cmd} className={btn} onClick={() => send(q.cmd, target, q.confirm)}>
            {q.label}
          </button>
        ))}
      </div>

      <div
        ref={logRef}
        className="mt-4 max-h-80 min-h-24 overflow-y-auto rounded-xl bg-black/5 p-3 font-mono text-xs"
        aria-live="polite"
      >
        {entries.length === 0 && (
          <p className="text-muted">ยังไม่มีคำสั่ง — กดปุ่มด้านบนหรือพิมพ์คำสั่งด้านล่าง</p>
        )}
        {entries.map((e) => (
          <div key={e.key} className="mb-3">
            <p className="font-semibold">
              [{new Date(e.at).toLocaleTimeString("th-TH")}] {e.target} &gt; {e.cmd}
            </p>
            {e.state === "wait" && <p className="text-muted">กำลังรอคำตอบ…</p>}
            {e.state === "timeout" && (
              <p className="text-bad-fg">
                ไม่ได้รับคำตอบ (คำสั่งอาจไม่ถึงบอร์ด หรือบอร์ดไม่ได้ส่งผลกลับ)
              </p>
            )}
            {e.state === "error" && <p className="text-bad-fg">{e.text}</p>}
            {e.state === "done" && <pre className="whitespace-pre-wrap break-words">{e.text}</pre>}
          </div>
        ))}
      </div>

      <div className="mt-3 flex gap-2">
        <input
          value={input}
          onChange={(e) => setInput(e.target.value)}
          onKeyDown={(e) => {
            if (e.key === "Enter") {
              send(input);
              setInput("");
            }
          }}
          placeholder={
            target === "gateway"
              ? "เช่น jog sun 300 | sync shade | fake -1.5 -3 85"
              : "เช่น t | p | s | c20"
          }
          aria-label="คำสั่ง"
          className="min-w-0 flex-1 rounded-lg border border-line bg-transparent px-3 py-2 font-mono text-sm"
        />
        <button
          className={btn}
          onClick={() => {
            send(input);
            setInput("");
          }}
        >
          ส่ง
        </button>
      </div>
    </section>
  );
}