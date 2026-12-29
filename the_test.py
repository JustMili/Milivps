import json
import urllib.error
import urllib.request

BASE = "http://127.0.0.1:8087"
TOKEN = "DEBUG"

#the big test
#cuz this shir is running on hopes and prayers
def req(method, path, body=None):
    data = None if body is None else json.dumps(body).encode()
    headers = {"Authorization": "Bearer " + TOKEN}
    if body is not None:
        headers["Content-Type"] = "application/json"
    r = urllib.request.Request(BASE + path, data=data, headers=headers, method=method)

    try:
        resp = urllib.request.urlopen(r, timeout=5)
        code = resp.status
        txt = resp.read().decode(errors="replace").strip()
    except urllib.error.HTTPError as e:
        code = e.code
        txt = e.read().decode(errors="replace").strip()
    except Exception as e:
        return None, str(e)
    try:
        return code, json.loads(txt)
    except Exception:
        return code, txt

calls = [
    ("GET", "/health", None),
    ("POST", "/api/add_server", {"id": "DEBUG", "name": "sv1", "type": 0}),
    ("POST", "/api/add_user", {"id": "DEBUG", "name": "u1", "level": 0}),
    ("POST", "/api/delete_server", {"id": "DEBUG", "server_id": "nope"}),
    ("POST", "/api/delete_user", {"id": "DEBUG", "user_id": "nope"}),
    ("GET", "/api/list_servers", {"id": "DEBUG"}),
    ("GET", "/api/list_users", {"id": "DEBUG"}),
    ("POST", "/api/ping_yourself", {"id": "DEBUG"}),
    ("GET", "/api/is_online", {"id": "DEBUG"}),
    ("POST", "/api/set_name", {"id": "DEBUG", "name": "server_type", "number": 0, "value": "vps"}),
    ("POST", "/api/delete_name", {"id": "DEBUG", "name": "server_type", "number": 0}),
    ("GET", "/api/get_names_size", {"id": "DEBUG", "name": "server_type"}),
    ("GET", "/api/get_name_list", {"id": "DEBUG", "name": "server_type"}),
    ("GET", "/api/get_name", {"id": "DEBUG", "name": "server_type", "number": 0}),
    ("POST", "/api/make_wake_config", {"id": "DEBUG", "access": [], "mac": ["AA:BB:CC:DD:EE:FF"]}),
    ("POST", "/api/add_wake_access", {"id": "DEBUG", "server_id": "DEBUG", "wake_id": "nope"}),
    ("POST", "/api/remove_wake_access", {"id": "DEBUG", "server_id": "DEBUG", "wake_id": "nope"}),
    ("POST", "/api/add_wake_mac", {"id": "DEBUG", "mac": "AA:BB:CC:DD:EE:FF", "wake_id": "nope"}),
    ("POST", "/api/remove_wake_mac", {"id": "DEBUG", "mac": "AA:BB:CC:DD:EE:FF", "wake_id": "nope"}),
    ("GET", "/api/list_mac", {"id": "DEBUG", "wake_id": "nope"}),
    ("POST", "/api/state_remove", {"id": "DEBUG", "state_id": "nope"}),
    ("POST", "/api/state_add_access", {"id": "DEBUG", "state_id": "nope", "server_id": "DEBUG"}),
    ("POST", "/api/state_remove_access", {"id": "DEBUG", "state_id": "nope", "server_id": "DEBUG"}),
    ("GET", "/api/get_state_value", {"id": "DEBUG", "state_id": "nope", "name": "x"}),
    ("POST", "/api/set_state_value", {"id": "DEBUG", "state_id": "nope", "name": "x", "value": True}),
]

state_nope_paths = {
    "/api/state_remove",
    "/api/state_add_access",
    "/api/state_remove_access",
    "/api/get_state_value",
    "/api/set_state_value",
}

ok = 0
err = 0
s5xx = 0
expected_ok_or_err = 0
unexpected = 0

for method, path, body in calls:
    code, payload = req(method, path, body)
    if code is None:
        s5xx += 1
        unexpected += 1
        print("DEAD", method, path, payload)
        continue
    if code in (200, 201):
        ok += 1
        expected_ok_or_err += 1
        tag = "OK"
    elif code >= 500:
        s5xx += 1
        unexpected += 1
        tag = "5XX"
    else:
        err += 1
        if path in state_nope_paths and code == 400:
            expected_ok_or_err += 1
        else:
            unexpected += 1
        tag = "ERR"

    print(f"{tag} {code} {method} {path} -> {payload}")

print("--- ROUNDTRIP CHECKS ----")

code, out = req("POST", "/api/set_name", {"id": "DEBUG", "name": "server_type", "number": 3, "value": "esp32"})
print("set_name", code, out)
code, out = req("GET", "/api/get_name", {"id": "DEBUG", "name": "server_type", "number": 3})
print("get_name", code, out, "match:", isinstance(out, dict) and out.get("value") == "esp32")
code, out = req("GET", "/api/get_name_list", {"id": "DEBUG", "name": "server_type"})
print("get_name_list", code, out)
code, out = req("POST", "/api/delete_name", {"id": "DEBUG", "name": "server_type", "number": 3})
print("delete_name", code, out)

code, mk = req("POST", "/api/make_wake_config", {"id": "DEBUG", "access": ["DEBUG"], "mac": ["11:22:33:44:55:66"]})
print("make_wake", code, mk)
wake_id = mk.get("wake_id") if isinstance(mk, dict) else None

if wake_id:
    wake_name = wake_id.split("/")[-1]
    code, out = req("POST", "/api/add_wake_mac", {"id": "DEBUG", "wake_id": wake_name, "mac": "aa-bb-cc-dd-ee-ff"})
    print("add_wake_mac", code, out)
    code, out = req("GET", "/api/list_mac", {"id": "DEBUG", "wake_id": wake_name})
    print("list_mac", code, out)
    code, out = req("POST", "/api/remove_wake_mac", {"id": "DEBUG", "wake_id": wake_name, "mac": "AA:BB:CC:DD:EE:FF"})
    print("remove_wake_mac", code, out)
    code, out = req("GET", "/api/list_mac", {"id": "DEBUG", "wake_id": wake_name})
    print("list_mac_after", code, out)

code, sv_before = req("GET", "/api/list_servers", {"id": "DEBUG"})
code, add_sv = req("POST", "/api/add_server", {"id": "DEBUG", "name": "tmp_sv", "type": 0})
code, sv_after = req("GET", "/api/list_servers", {"id": "DEBUG"})

print("servers before/after:", code, len(sv_before.get("servers", [])) if isinstance(sv_before, dict) else None, "->", len(sv_after.get("servers", [])) if isinstance(sv_after, dict) else None)

code, st_get = req("GET", "/api/get_state_value", {"id": "DEBUG", "state_id": "light", "name": "on"})
if code in (200, 201) and isinstance(st_get, dict):
    old_val = st_get.get("value")
    new_val = not old_val if isinstance(old_val, bool) else old_val
    code, st_set = req("POST", "/api/set_state_value", {"id": "DEBUG", "state_id": "light", "name": "on", "value": new_val})
    code, st_chk = req("GET", "/api/get_state_value", {"id": "DEBUG", "state_id": "light", "name": "on"})
    print("state roundtrip:", old_val, "->", new_val, "got:", st_chk, "match:", isinstance(st_chk, dict) and st_chk.get("value") == new_val)
    req("POST", "/api/set_state_value", {"id": "DEBUG", "state_id": "light", "name": "on", "value": old_val})
else:
    print("state roundtrip skipped (no 'light' state file):", code, st_get)

print("done -> ok:", ok, "err:", err, "5xx:", s5xx, "expected:", expected_ok_or_err, "unexpected:", unexpected)

'''
for tests you can make in data_folder/states:
[bool]
on
true
[access]
DEBUG
'''

