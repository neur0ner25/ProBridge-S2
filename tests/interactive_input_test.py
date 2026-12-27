#!/usr/bin/env python3
"""Read-only evdev walkthrough: python3 -I tests/interactive_input_test.py."""
import argparse
from datetime import datetime
import json
from pathlib import Path
import select
import sys
import tempfile
import time

try:
    import evdev
    from evdev import ecodes as E
except ImportError:
    raise SystemExit("Нужен Python-модуль evdev (пакет python-evdev в Arch Linux).")

AXES = {0: "LX", 1: "LY", 3: "RX", 5: "RY"}
DIRECTIONS = (("вверх", 0, 1), ("вправо-вверх", 1, 1),
              ("вправо", 1, 0), ("вправо-вниз", 1, -1),
              ("вниз", 0, -1), ("влево-вниз", -1, -1),
              ("влево", -1, 0), ("влево-вверх", -1, 1))
# hid-generic maps sequential HID button usages, NOT Nintendo button names.
KEY_LABELS = dict(zip(
    (*range(304, 320), *range(704, 709)),
    ("B", "A", "Y", "X", "R/RB", "ZR/RT", "+/Start", "R3",
     "крестовина вниз", "крестовина вправо", "крестовина влево", "крестовина вверх",
     "L/LB", "ZL/LT", "-/Select", "L3", "Home", "Capture", "GR", "GL", "C")))
BUTTON_CODES = (305, 304, 307, 306, 315, 313, 312, 314, 316, 308, 317, 309,
                318, 310, 704, 705, 319, 311)
BUTTONS = ("A (правая лицевая)", "B (нижняя лицевая)",
           "X (верхняя лицевая)", "Y (левая лицевая)",
           "крестовина вверх", "крестовина вправо", "крестовина вниз",
           "крестовина влево", "L / LB — верхняя левая плечевая кнопка",
           "R / RB — верхняя правая плечевая кнопка",
           "ZL / LT — нижний левый курок (нажми до упора)",
           "ZR / RT — нижний правый курок (нажми до упора)",
           "минус / Select", "плюс / Start", "Home / Guide",
           "Capture / снимок (если есть)", "нажатие левого стика / L3",
           "нажатие правого стика / R3")


def discover(path=None):
    paths = [path] if path else [
        "/dev/input/by-id/usb-Nintendo_Switch_2_Pro_Controller_00-event-joystick",
        *evdev.list_devices()]
    for candidate in paths:
        try:
            dev = evdev.InputDevice(candidate)
            if (dev.info.vendor, dev.info.product) == (0x057E, 0x2069):
                return dev
            dev.close()
        except OSError:
            pass
    raise RuntimeError("Нет доступного evdev Nintendo 057e:2069. Проверь подключение и права на /dev/input/event*.")


def snapshot(dev):
    return ({str(c): dev.absinfo(c).value for c in AXES}, dev.active_keys())


def assess_direction(values, xc, yc, dx, dy):
    """Only a broad diagnostic, not a calibration or TMR conformance test."""
    for code, direction in ((xc, dx), (yc, dy)):
        # packStick deliberately uses center 2048 and radius 1600, not 2047.5.
        value = (values[str(code)] - 2048) / 1600
        if direction and value * direction < 0.40:
            return "CHECK: ожидаемое отклонение не достигнуто"
        if not direction and abs(value) > 0.35:
            return "CHECK: заметно отклонена поперечная ось"
    return "OK: направление соответствует (приблизительная проверка)"


class Walkthrough:
    def __init__(self, dev, folder):
        self.dev, self.folder = dev, folder
        self.data = {
            "started": datetime.now().astimezone().isoformat(),
            "device": {"path": dev.path, "name": dev.name,
                       "vid": dev.info.vendor, "pid": dev.info.product},
            "axis_info": {str(c): list(dev.absinfo(c)) for c in AXES},
            "limits": {str(c): [dev.absinfo(c).min, dev.absinfo(c).max] for c in AXES},
            "phases": [], "status": "in progress",
            "limitations": [
                "Read-only evdev; no calibration, rumble or USB commands.",
                "Linux fuzz filters small changes; no raw sensor drift measurement.",
                "Event gaps are not USB latency: unchanged reports produce no events.",
                "This does not verify flash-save duration, TMR formula or calibration persistence.",
                "CHECK is diagnostic, not proof of a firmware defect."]}
        self.save()

    def save(self):
        target = self.folder / "report.json"
        temp = self.folder / "report.json.tmp"
        temp.write_text(json.dumps(self.data, ensure_ascii=False, indent=2) + "\n")
        temp.replace(target)
        lines = ["ProBridge-S2 — интерактивная проверка", self.data["started"],
                 "Статус: " + self.data["status"],
                 "Оси: 0=LX, 1=LY, 3=RX, 5=RY. Номинальный центр: 2048.",
                 "CHECK требует разбора; это не автоматический диагноз прошивки.", ""]
        for phase in self.data["phases"]:
            lines += [phase["name"], json.dumps(
                {k: v for k, v in phase.items() if k not in ("name", "samples")},
                ensure_ascii=False), ""]
        lines += ["Ограничения:", *self.data["limitations"]]
        (self.folder / "report.txt").write_text("\n".join(lines) + "\n")

    def ready(self, title):
        print("\n" + title)
        answer = input("Enter — начать, s + Enter — пропустить, q + Enter — закончить: ").strip().lower()
        if answer == "q":
            raise KeyboardInterrupt
        if answer == "s":
            self.data["phases"].append({"name": title, "skipped": True})
            self.save()
            return False
        return True

    def capture(self, name, seconds):
        # Discard events queued while the user was reading instructions.
        while select.select([self.dev.fd], [], [], 0)[0]:
            list(self.dev.read())
        axes, keys = snapshot(self.dev)
        phase = {"name": name, "seconds_requested": seconds,
                 "initial": dict(axes), "keys_initial": keys,
                 "ranges": {c: [v, v] for c, v in axes.items()},
                 "presses": {}, "releases": {}, "axis_events": 0, "syn_dropped": 0,
                 "samples": [], "max_event_gap_s": None}
        self.data["phases"].append(phase)
        start = time.monotonic()
        last_sample, last_event, last_print = -1, None, -1
        dropped = False
        try:
            while time.monotonic() - start < seconds:
                elapsed = time.monotonic() - start
                if int(elapsed) != last_print:
                    last_print = int(elapsed)
                    print(f"\r  Осталось {max(0, seconds - elapsed):4.1f} с | " +
                          " ".join(f"{AXES[int(c)]}={v:4}" for c, v in axes.items()),
                          end="", flush=True)
                if not select.select([self.dev.fd], [], [], min(0.05, max(0, seconds - elapsed)))[0]:
                    continue
                for event in self.dev.read():
                    if event.type == E.EV_SYN and event.code == E.SYN_DROPPED:
                        phase["syn_dropped"] += 1
                        dropped = True
                        continue
                    if dropped:
                        if event.type == E.EV_SYN and event.code == E.SYN_REPORT:
                            axes, keys = snapshot(self.dev)
                            dropped = False
                        continue
                    if event.type in (E.EV_ABS, E.EV_KEY):
                        stamp = event.timestamp()
                        if last_event is not None:
                            phase["max_event_gap_s"] = max(phase["max_event_gap_s"] or 0, stamp - last_event)
                        last_event = stamp
                    if event.type == E.EV_ABS and event.code in AXES:
                        phase["axis_events"] += 1
                        code = str(event.code)
                        axes[code] = event.value
                        span = phase["ranges"][code]
                        span[:] = [min(span[0], event.value), max(span[1], event.value)]
                    if event.type == E.EV_KEY and event.value in (0, 1):
                        category = "presses" if event.value else "releases"
                        key = str(event.code)
                        phase[category][key] = phase[category].get(key, 0) + 1
                    if event.type == E.EV_SYN and event.code == E.SYN_REPORT and elapsed - last_sample >= 0.02:
                        phase["samples"].append([round(elapsed, 3), *[axes[str(c)] for c in AXES]])
                        last_sample = elapsed
        finally:
            phase["elapsed_s"] = round(time.monotonic() - start, 3)
            phase["last_observed"] = dict(axes)
            try:
                phase["final"], phase["keys_final"] = snapshot(self.dev)
            except OSError:
                phase["device_unavailable_at_end"] = True
            print()
            self.save()
        return phase

    def phase(self, title, seconds, prompt=True):
        if prompt and not self.ready(title):
            return None
        if not prompt:
            print("\n" + title)
        return self.capture(title, seconds)

    def run_buttons(self):
        print("\nСейчас кнопки. Во время окна нажми указанную кнопку ОДИН раз и отпусти.\n"
              "Ориентируйся по положению лицевых кнопок, если надписи отличаются.\n"
              "В шагах L/R нажимай только верхние плечевые кнопки, НЕ нижние курки.\n"
              "У курков ZL/ZR будут отдельные шаги.\n"
              "Не удерживай комбинации: они могут включать настройки прошивки.")
        for button, expected in zip(BUTTONS, BUTTON_CODES):
            p = self.phase("Кнопка: " + button, 6)
            if p:
                labels = {f"{code}: {KEY_LABELS.get(int(code), '?')}": count
                          for code, count in p["presses"].items()}
                code = str(expected)
                p["expected_code"] = expected
                p["button_check"] = (
                    "OK: одна ожидаемая кнопка нажата и отпущена"
                    if p["presses"] == {code: 1} and p["releases"] == {code: 1}
                    and not p.get("keys_initial") and not p.get("keys_final")
                    else "CHECK: пропуск, другая кнопка или несколько событий")
                print("  Нажатия:", labels or "не обнаружены")
                print(" ", p["button_check"])
                self.save()

    def run(self):
        self.phase("Покой: положи геймпад, отпусти всё и не касайся его.", 10)
        self.run_buttons()
        for label, xc, yc in (("Левый", 0, 1), ("Правый", 3, 5)):
            print(f"\n{label} стик. Для каждого направления: отклони ДО УПОРА,\n"
                  "нажми Enter свободной рукой и удерживай до конца окна.\n"
                  "Потом будет отдельная проверка отпускания.")
            for direction, dx, dy in DIRECTIONS:
                p = self.phase(f"{label} стик: удерживай {direction} до конца окна.", 2.5)
                if p and "final" in p:
                    p["direction_check"] = assess_direction(p["final"], xc, yc, dx, dy)
                    print(" ", p["direction_check"])
                    self.save()
            self.phase(f"{label} стик: за 10 секунд сделай 3 медленных полных круга по краю.", 10)
            self.phase(f"{label} стик: резко отклони и отпусти несколько раз в разных направлениях.", 8)
            self.phase(f"{label} стик: теперь отпусти ВСЁ и не касайся геймпада.", 5)
        self.phase("Плавность: медленно двигай оба стика из центра к краям и обратно, без кнопок.", 15)
        print("\nНеобязательная проверка отключения приёмника. Сам донгл оставь в ПК!\n"
              "В следующем окне удерживай обычную лицевую кнопку и отклони стик;\n"
              "вынь ТОЛЬКО 8BitDo-приёмник из донгла, затем отпусти геймпад.\n"
              "Приёмник пока не вставляй. Если неудобно — пропусти шаг.\n"
              "Тест не может отличить вынимание приёмника от обычного отпускания.")
        p = self.phase("Отключение приёмника (не донгла): выполни действия за 12 секунд.", 12)
        if p:
            self.phase("Приёмник ещё отключён: все кнопки и оси должны быть нейтральны.", 4)
            self.phase("Вставь приёмник, дождись связи; в окне подвигай стики и нажми A/B.", 10)
            self.phase("После восстановления связи: отпусти всё.", 5)
        self.data["subjective_notes"] = input("\nЧто заметил: задержки, рывки, залипания? Можно просто Enter: ")
        self.data["status"] = "completed"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--device", help="Путь /dev/input/eventN; обычно определяется автоматически")
    parser.add_argument("--output-dir", type=Path, default=Path("firmware_builds/input_reports"))
    parser.add_argument("--buttons-only", action="store_true", help="Повторить только кнопки и курки")
    parser.add_argument("--smoke", action="store_true", help="Только 2 секунды покоя, без вопросов")
    args = parser.parse_args()
    if not args.smoke and not sys.stdin.isatty():
        parser.error("Запусти в обычном интерактивном терминале.")
    try:
        dev = discover(args.device)
    except RuntimeError as exc:
        parser.exit(1, str(exc) + "\n")
    session = None
    try:
        missing = set(AXES) - {c for c, _ in dev.capabilities().get(E.EV_ABS, [])}
        if missing:
            raise RuntimeError(f"Неожиданный набор осей, отсутствуют: {missing}")
        args.output_dir.mkdir(parents=True, exist_ok=True)
        folder = Path(tempfile.mkdtemp(prefix=datetime.now().strftime("%Y%m%d_%H%M%S_"), dir=args.output_dir)).resolve()
        session = Walkthrough(dev, folder)
        print(f"Найден: {dev.name}, {dev.path}\nОтчёты: {folder}\n"
              "Только чтение. Калибровка и настройки не меняются скриптом.\n"
              "Закрой игры и программы переназначения кнопок: устройство не захватывается эксклюзивно.\n"
              "Около 6–10 минут. Ctrl+C сохранит частичный отчёт.\n"
              "Скрипт не проверяет вибрацию и сохранение калибровки.")
        if args.smoke:
            session.phase("Smoke: покой", 2, prompt=False)
            session.data["status"] = "smoke only"
        elif args.buttons_only:
            session.run_buttons()
            session.data["status"] = "buttons only completed"
        else:
            session.run()
    except (KeyboardInterrupt, EOFError):
        if session:
            session.data["status"] = "interrupted by user"
        print("\nОстановлено. Частичный отчёт сохранён.")
    except (OSError, RuntimeError) as exc:
        if session:
            session.data["status"] = "error: " + str(exc)
        print(f"\nОшибка: {exc}", file=sys.stderr)
        return 1
    finally:
        dev.close()
        if session:
            session.save()
            print(f"\nОтчёт: {session.folder / 'report.txt'}\n"
                  f"Подробные данные: {session.folder / 'report.json'}\n"
                  "Для разбора пришли оба файла или просто напиши, что закончил.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
