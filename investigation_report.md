# מבצע B7 — דוח חקירה

**אל:** שירות הביטחון הכללי (שב״כ) ועיריית באר שבע  
**סטודנט/ית 1 — שם מלא:** יובל וינסברג  
**מספר זהות:** 212377741  
**סטודנט/ית 2 — שם מלא (אם יש):** עמית סבירו  
**מספר זהות (אם יש):** 211805833  
**תאריך:** 18/11/26

> זהו דוח פרטי המוגש לצוות הקורס. מספרי הזהות משמשים לאימות קודי הגישה האישיים, ומותר לכלול אותם רק בדוח זה — לא בקוד המקור, בקובצי הראיות או בפלט התוכניות.
>
> ענו **בקצרה ובמילים שלכם**. אין צורך לתאר מחדש את הקוד או להעתיק את הוראות המשימה; התמקדו במה שגיליתם ובהחלטות הטכניות החשובות. אין להדביק פלט תוכנית מלא או צילומי מסך. תשובה קצרה ומנומקת מספיקה, ואין דרישת מינימום לאורך.
>
> מלאו כל פרק **רק לאחר השלמת המשימה המתאימה והרצתה בהצלחה**, כדי להסתמך על הממצאים שנחשפו בפועל.

## משימה 1 — השידור המיורט

### ממצאים

מה גיליתם בתשדורות, ומהו הממצא החשוב ביותר להמשך החקירה? ציינו את קוד הגישה בפורמט `B7-M1-XXXXXXXX`.

**תשובת הצוות:**

Doofenshmirtz is behind Operation Beershevanator, and Plankton built the encryption. Most messages are noise, but the important ones are about the agents: Plankton allocated space for too few agents, and Evil Morty wants agent 67 hidden from the official report. So there's a hidden agent and probably an undersized agents array, which leads to mission 2.

The code parts come from the valid `CONTROL` records (a second `PART_TWO` with `UUFS` failed the checksum). Access code: `B7-M1-HFICVPFS`

### הבנה טכנית

הביאו **דוגמה אחת** לרשומה פגומה (אמיתית מהראיות או דוגמה שיצרתם), והסבירו מה גורם ל־`process_transmission` לדחות אותה. אין צורך לתאר את אלגוריתם הפענוח כולו.

**תשובת הצוות:**

`CONTROL|13|42|FSHH_BJG_GENC_RQBP_FFRPPN` has a valid structure, but it decodes to `ACCESS_CODE_PART_TWO_UUFS`, whose checksum is 41 and not 42. The checksum doesn't match, so `process_transmission` prints `[INVALID]` and returns 0.

---

## משימה 2 — הסוכן שלא קיים

### ממצאים

אילו אירועי גישה חריגים גיליתם, ומה אפשר להסיק מהם על סוכן 67? ציינו את קוד הגישה בפורמט `B7-M2-XXXXXXXX`.

**תשובת הצוות:**

Agent 67 isn't in the agent database at all, but the log shows 8 accesses by 67 that were granted anyway, including the control system, the BGU cameras and Evil Morty's private comms. So someone is using an unregistered account to get into critical systems, and Morty is covering for it. The other unusual events were correctly denied, so they aren't breaches.

Access code: `B7-M2-CCRZLMJW`

### הבנה טכנית

1. מדוע `find_agent` מחזירה מצביע לאיבר המקורי במערך ולא כתובת של משתנה מקומי?
2. מדוע אפשר לחשב את מספר האיברים במערך `working` באמצעות `sizeof` מתוך `main.c`, אבל לא מתוך הפרמטר `dest` של `copy_agents`?

**תשובת הצוות:**

1. The caller needs to change the real agent so it has to get the address inside the array. A local variable disappears when the function returns, so its address would point to invalid memory.

2. In main, `working` is a real array, so `sizeof working` is the size of all 16 elements. When it's passed to `copy_agents` it turns into a pointer, so `sizeof dest` is just the size of a pointer. That's why the capacity needs to be passed separately.

---

## משימה 3 — הגיבוי שפלנקטון שכח

### ממצאים

מה למדתם מההתכתבויות ששוחזרו, וכיצד הן משפיעות על המשך המבצע? ציינו את קוד ההשלמה בפורמט `B7-M3-XXXXXXXX`.

**תשובת הצוות:**

The recovered messages show the plan: the Beershevanator activates at midnight to take over traffic, access systems and city infrastructure, and it's paid for by Iranian sponsors. Plankton opened PORT_8080 for Greta's ships, and Doofenshmirtz connected a self-destruct button to the server so it can be pressed remotely. Most importantly, Evil Morty and agent 67 have a private channel that keeps working even if the Beershevanator stops, and the others don't know about it. So stopping the machine isn't enough. we need to deal with 67 and Morty too.

Access code: `B7-M3-XIEQJNMM`

### הבנה טכנית

1. הבחינו בין **קלט מושאל** לבין זיכרון שבבעלות `MessageStore`: מה מותר לשחרר ומי אחראי לכך?
2. נניח שהקצאת זיכרון נכשלת באמצע `store_clone`. מה חייב לקרות להקצאות שכבר בוצעו ולמצב של `dest`, ומדוע?

**תשובת הצוות:**

1. A `const char *` passed in is borrowed. We can read it and copy it, but we don't keep its address and we never free it, since the caller owns it. The store owns its `messages` array and every `text` that `message_init` allocated, so only the store frees them, through `message_free` and `store_free`.

2. Everything `dest` already allocated - the array and the strings copied so far has to be freed, and `dest` has to go back to empty. Otherwise the memory leaks and `dest` is left as a half copy that looks valid. We do it by calling `store_free(dest)` before returning 0.

---

## משימה 4 — הבקר השבור של פלנקטון

### ממצאים

מה הצלחתם לשחזר בבקר, ומה עדיין מונע את השלמת הפעולה? ציינו את קוד ההשלמה בפורמט `B7-M4-XXXXXXXX`.

**תשובת הצוות:**

After fixing the four bugs the emergency controller works. We recovered the command categories (including `EMERGENCY_CONTROL`), the self-destruct component (`EMERGENCY_CORE` at index 2, role `SELF_DESTRUCT_INTERFACE`), the emergency workflow `PREPARE_EMERGENCY` → `REQUEST_AUTHORIZATION` → `EXECUTE_COMMAND`, and a pending `SELF_DESTRUCT_PREPARE` command. The self-destruct interface is ready, but the command can't run yet because the authorization step is missing, and the Beershevanator is still set to activate at midnight. So the next step is to get that authorization.

Access code: `B7-M4-CCIAFQVB`

### תיעוד התיקונים

**לכל אחד מהשלבים A–D**, תעדו בקצרה: מה היה שורש התקלה, מה שיניתם ומדוע התיקון עובד, ואיזו בדיקה מאמתת אותו (קלט או תרחיש ותוצאה צפויה). מספיקות כמה שורות לכל שלב.

**שלב A:**

Bug: the check `length > capacity` let a command with `length == capacity` through, so `memcpy` wrote the `'\0'` one byte past the buffer (off-by-one).
Fix: changed it to `length >= capacity`, so there must be room for the terminator too.
Test: `"ABC"` with capacity 3 returns 0 and leaves `output` as `""`; with capacity 4 it returns 1 and copies `"ABC"`. `make test-a` and `make debug-a` pass.

**שלב B:**

Bug: `(size_t)index > count` accepted `index == count` and returned the address right after the end of the array (valid indexes are only `0..count-1`).
Fix: changed it to `>=`. The cast to `size_t` is safe because `index < 0` is checked before it.
Test: in an array of 3 units, index 3 returns `NULL` and index 2 returns `&units[2]`. `make test-b` passes.

**שלב C:**

Bug: `memmove` takes a number of bytes, but it got `remaining`, which is a number of commands. So only 2 bytes were moved instead of 72: one command ended up with the next command's `id` but its own `payload`, and the last command was wiped by the `memset`.
Fix: pass `remaining * sizeof(*commands)`.
Test: removing index 1 from `ONE, TWO, THREE, FOUR` gives `ONE, THREE, FOUR` with `count == 3` and the freed slot zeroed. Removing the first, last and only command also works. `make test-c` and `make debug-c` pass.

**שלב D:**

Bug: `controller_schedule` freed `command->text` right after saving the command, so the pending command pointed to freed memory (use after free when reading it, double free when executing it). `make debug-d` reported a leak from `controller.c:65`.
Fix: removed that `free`. The text belongs to the command, and it is freed only in `controller_execute_pending`, after it has been copied out.
Test: schedule a command, change the source string, then execute it. The output has the original text, `*pending` becomes `NULL`, and `make debug-d` shows no leaks.

### חקירת GDB אחת

בחרו **שלב אחד בלבד** מבין A–D. היכן עצרתם, באילו פקודות עיקריות השתמשתם, מה ראיתם בפועל וכיצד התצפית עזרה לזהות את התקלה? אין צורך בתמליל או בצילום מסך.

**תשובת הצוות:**

We chose stage C. Plain gdb can't attach inside Docker on Apple, so we ran the test under qemu's gdb stub (`B7_M4_MODE=C qgdb ./mission4_gdb`). We set `break controller.c:43` in `controller_remove_command` and used `continue`; it stopped on a call with `index=1` and a queue of 4 commands. `print remaining` showed 2, but `print sizeof(*commands)` showed 36, so `memmove` was going to move 2 bytes instead of 72. After stepping over the `memmove` with `next`, `print commands[0]@4` showed that element 1 had become `{id = 3, payload = "TWO"}`. After the `memset`, `FOUR` was gone and `count` was 3. This showed that the third argument of `memmove` is a byte count, not an element count.

---

## משימה 5 — הפקודה האחרונה

### ממצאים

מה גיליתם על תהליך ההרשאה, מה הייתה תוצאת המבצע ומה נשאר לא ידוע בסיום החקירה? ציינו את קוד ההשלמה בפורמט `B7-M5-XXXXXXXX`. התבססו רק על המידע שנחשף בהרצה.

**תשובת הצוות:**

The evidence had a pending authorization for our request and unit from an admin approver (clearance 5), but it wasn't approved yet. The missing approval came through `PORT_8080`. Plankton had given Greta administrator privileges on the port and left the emergency authorization interface connected to her admin session, and that is how the request got approved. After validation the self-destruct command was sent, the Beershevanator was destroyed and Be'er Sheva is safe.

What is still unknown: the Beershevanator was only a distraction. Evil Morty's real target was a classified project developed at Ben-Gurion University with the government. Agent 67 reached it, disguised in the stolen David the Camel costume, but it isn't known whether any information was accessed or copied. Evil Morty is still at large and Agent 67's real identity is unknown.

Access code: `B7-M5-KYHFYJVL`

### הבנה טכנית

1. מה ההבדל בין בקשת חירום שממתינה לאישור לבין בקשה שאושרה, ומדוע לא מספיק לשנות את שדה האישור ידנית?
2. אילו נתונים בבקשה חייבים להישמר בעותק עצמאי, ומה עלול לקרות אם נשמרים רק מצביעים למאגר הראיות?
3. תארו **מקרה כשל אחד** שבו אסור לשלוח את פקודת הביצוע, והסבירו מה בקוד מונע זאת.

**תשובת הצוות:**

1. A pending request has `approved == 0`: it was found and prepared, but nobody with authority approved it yet. An approved request has `approved == 1` because the authorization service (`mission5_authorize_via_port`) actually granted it. Changing the field by hand would only make the request look approved, without a real approval behind it, so it would bypass the exact check the controller relies on. That's why our code only reads `approved`: `find_authorization` looks for 0, `validate_emergency_request` requires 1, and nothing in our code writes it.

2. The device name and the steps array are heap copies owned by the request (`malloc` + `memcpy`), and `mode`, `action` and the authorization record are copied by value into the struct. If the request only kept pointers into the evidence store, then after `mission5_evidence_free` (or any change to the source) they would point to freed or changed memory. The request could then be read as garbage, fail validation, or crash (use after free). Also, because `authorization` is a copy, approving it doesn't change the original record in the evidence.

3. Example: the steps arrive in the wrong order, for example `[1, 3, 2]`, so "execute" comes before "authorize". `validate_emergency_request` checks `step_count == 3` first and then `steps[0..2] == 1, 2, 3`, so it returns 0. In `main.c`, `request_valid` is 0, so the code jumps to `cleanup` and never calls `mission5_submit_request`. The same happens if `approved` is still 0 or the clearance is below `M5_ADMIN_CLEARANCE`.
