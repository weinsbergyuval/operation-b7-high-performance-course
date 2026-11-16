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

The recovered messages show the plan: the Beershevanator activates at midnight to take over traffic, access systems and city infrastructure, and it's paid for by Iranian sponsors. Plankton opened PORT_8080 for Greta's ships, and Doofenshmirtz connected a self-destruct button to the server so it can be pressed remotely. Most importantly, Evil Morty and agent 67 have a private channel that keeps working even if the Beershevanator stops, and the others don't know about it. So stopping the machine isn't enough. We need to deal with 67 and Morty too.

Access code: `B7-M3-XIEQJNMM`

### הבנה טכנית

1. הבחינו בין **קלט מושאל** לבין זיכרון שבבעלות `MessageStore`: מה מותר לשחרר ומי אחראי לכך?
2. נניח שהקצאת זיכרון נכשלת באמצע `store_clone`. מה חייב לקרות להקצאות שכבר בוצעו ולמצב של `dest`, ומדוע?

**תשובת הצוות:**

1. A `const char *` passed in is borrowed. We can read it and copy it, but we don't keep its address and we never free it, since the caller owns it. The store owns its `messages` array and every `text` that `message_init` allocated, so only the store frees them, through `message_free` and `store_free`.

2. Everything `dest` already allocated (the array and the strings copied so far) has to be freed, and `dest` has to go back to empty. Otherwise the memory leaks and `dest` is left as a half copy that looks valid. We do it by calling `store_free(dest)` before returning 0.

---

## משימה 4 — הבקר השבור של פלנקטון

### ממצאים

מה הצלחתם לשחזר בבקר, ומה עדיין מונע את השלמת הפעולה? ציינו את קוד ההשלמה בפורמט `B7-M4-XXXXXXXX`.

**תשובת הצוות:**

After fixing the four bugs the controller works again. We found the self-destruct component, `EMERGENCY_CORE` at index 2, and the emergency steps: prepare, request authorization and execute. A `SELF_DESTRUCT_PREPARE` command is waiting, but it can't run because there's no authorization yet, and the machine is still set for midnight. So next we need to get that authorization.

Access code: `B7-M4-CCIAFQVB`

### תיעוד התיקונים

**לכל אחד מהשלבים A–D**, תעדו בקצרה: מה היה שורש התקלה, מה שיניתם ומדוע התיקון עובד, ואיזו בדיקה מאמתת אותו (קלט או תרחיש ותוצאה צפויה). מספיקות כמה שורות לכל שלב.

**שלב A:**

Bug: the check was `length > capacity`, so a string as long as the capacity got through and the `'\0'` was written one byte past the buffer.
Fix: changed it to `>=` so there's room for the `'\0'` too.
Test: "ABC" with capacity 3 now returns 0, and with capacity 4 it copies "ABC". `make test-a` passes.

**שלב B:**

Bug: `index > count` let `index == count` through, which is one past the end of the array.
Fix: changed it to `>=`.
Test: with 3 units, index 3 returns NULL and index 2 returns the last unit. `make test-b` passes.

**שלב C:**

Bug: `memmove` got the number of commands instead of the number of bytes, so it moved 2 bytes instead of 72 and the commands got mixed up.
Fix: multiply it by `sizeof(*commands)`.
Test: removing TWO from ONE, TWO, THREE, FOUR gives ONE, THREE, FOUR with count 3. `make test-c` passes.

**שלב D:**

Bug: `controller_schedule` freed the command's text right after saving it, so the pending command pointed to freed memory. `make debug-d` showed a leak from `controller.c:65`.
Fix: removed that `free`. The text is freed later in `controller_execute_pending`, after it's copied out.
Test: schedule a command and run it. The output has the right text and `make debug-d` shows no leaks.

### חקירת GDB אחת

בחרו **שלב אחד בלבד** מבין A–D. היכן עצרתם, באילו פקודות עיקריות השתמשתם, מה ראיתם בפועל וכיצד התצפית עזרה לזהות את התקלה? אין צורך בתמליל או בצילום מסך.

**תשובת הצוות:**

We chose stage C. Regular gdb didn't work inside Docker on our Mac, so we used qemu's gdb stub (`B7_M4_MODE=C qgdb ./mission4_gdb`). We put `break controller.c:43` in `controller_remove_command` and ran `continue` until it stopped with index 1 and 4 commands in the queue. `print remaining` showed 2 and `print sizeof(*commands)` showed 36, so `memmove` was about to move 2 bytes instead of 72. After `next`, `print commands[0]@4` showed element 1 as `{id = 3, payload = "TWO"}`, half of one command and half of another. That's how we saw that the third argument of `memmove` is in bytes, not elements.

---

## משימה 5 — הפקודה האחרונה

### ממצאים

מה גיליתם על תהליך ההרשאה, מה הייתה תוצאת המבצע ומה נשאר לא ידוע בסיום החקירה? ציינו את קוד ההשלמה בפורמט `B7-M5-XXXXXXXX`. התבססו רק על המידע שנחשף בהרצה.

**תשובת הצוות:**

We found a pending authorization for our request from an admin with clearance 5, but it wasn't approved yet. The approval came through `PORT_8080`, because Plankton gave Greta admin rights on the port and left the emergency authorization connected to her session. After that the self-destruct command was sent and the Beershevanator was destroyed.

What's still unknown: the whole attack was a distraction. Morty's real target was a classified project at Ben-Gurion University, and agent 67 got to it dressed in the stolen David the Camel costume. We don't know if anything was copied, Morty is still free, and we don't know who 67 really is.

Access code: `B7-M5-KYHFYJVL`

### הבנה טכנית

1. מה ההבדל בין בקשת חירום שממתינה לאישור לבין בקשה שאושרה, ומדוע לא מספיק לשנות את שדה האישור ידנית?
2. אילו נתונים בבקשה חייבים להישמר בעותק עצמאי, ומה עלול לקרות אם נשמרים רק מצביעים למאגר הראיות?
3. תארו **מקרה כשל אחד** שבו אסור לשלוח את פקודת הביצוע, והסבירו מה בקוד מונע זאת.

**תשובת הצוות:**

1. A pending request has `approved == 0`, so nobody with authority approved it yet. An approved one has `approved == 1` because the authorization service really approved it. If we just set it to 1 ourselves, the request would look approved without anyone approving it, which defeats the whole check. So our code only reads `approved` and never writes it.

2. The device name and the steps array have to be our own copies, made with `malloc` and copied over. The mode, action and authorization record are copied into the struct too. If we only kept pointers to the evidence, they would point to freed memory once the evidence is freed, and the request could turn into garbage or crash the program.

3. If the steps come in the wrong order, like 1, 3, 2, then execute happens before authorization. `validate_emergency_request` checks that there are exactly 3 steps in the order 1, 2, 3, so it returns 0. Then `main` jumps to cleanup and never calls `mission5_submit_request`.
