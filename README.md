<p align="center">
  <img src="media/milivps_asciiart.png" alt="MiliVPS Banner" />
</p>

# MiliVPS (v0.1.0 - SUPER BETA)

> **Disclaimer:** This is a rough first release and may throw some confusing logs or error codes and you might be disappointed that I didn't add endpoints for some actions. I'm planning to clean that up and add better error handling in future versions + new features. (It's called SUPER BETA for a reason) :)


A lightweight, low RAM HTTP server made for small homelabs (definitely not datacenters). The #1 priority is using as little RAM as possible without adding too much latency sooo it trades memory for disk reads :)

### Good to know before you start
* **Linux only.** (for now)
* **Single-threaded:** ONE thread for now. No multithreading yet.
* **No HTTPS:** Runs plain HTTP (`http://0.0.0.0:<port>`). Probably works fine over Tailscale or a local network. I personally recommend using a reverse proxy that handles HTTPS certificates if you want to expose it to the internet.
* **Super Beta workflow:** For now, this project is mostly "write your config and data files before startup." There aren't enough live endpoints yet to make every change on the fly.
* **Security tip:** Run it as an unprivileged user so a vulnerability can't take over your VPS, while keeping other users out of your data files. (The install script handles this for you by creating a `milivps` user with locked-down permissions).
* > **Very important:** The install/uninstall scripts make/delete a user with locked-down permissions (`milivps`) so if you don't want this take the `milivps` executable and configure your own environment.


---

## Installation & Uninstallation

Go to the **[Releases page](../../releases)** and download the release (or build it yourself with `make`). **Linux only** (for now). The installation script creates a **secure, unprivileged** environment for Milivps so if a security vulnerability is exploited, the attacker cannot access the rest of the host machine.

### 1. `config.txt` (optional)

To change the defaults, put a `config.txt` **next to `install_milivps.sh`** (or create `/var/lib/milivps/config.txt` after installing and restart).

```
port=8087
data_dir=data_folder
max_ram_users=250
max_ram_servers=2000
```

* When installed as a service, `data_dir` must be a relative path or a path inside `/var/lib/milivps`. With systemd the service can't write your data anywhere else.
* Use a port of `1024` or higher. The service runs unprivileged.

>**Attention:** If Milivps doesn't find `config.txt` it switches to default values (listed above).

### 2. Run the installer

```bash
sudo ./install_milivps.sh
```

What it does:
* Creates the `milivps` system user and group
* Installs the binary to `/usr/local/bin/milivps` and a restart wrapper to `/usr/local/bin/milivps-daemon`
* Creates `/var/lib/milivps` (only `milivps` and root can access it) and copies your `config.txt` there
* Creates the log file `/var/log/milivps/milivps.log`. The wrapper checks it every 30 seconds, rotates it at about 10MB and keeps 3 old files
* Starts MiliVPS as a `systemd` service (`milivps.service`), enabled at boot. Without systemd it starts as a background process, which **does not** come back after a reboot

The installer does **not** create the data folder. MiliVPS creates it by itself on startup if it doesn't exist (by default `/var/lib/milivps/data_folder`), along with its subfolders.

### Changing things after install

The config that is actually used is `/var/lib/milivps/config.txt`. Edit it, then restart:

```bash
sudo systemctl restart milivps
```

Without systemd, run the installer again to restart.

If you add data files by hand with `sudo`, give them back to the service user before restarting:

```bash
sudo chown -R milivps:milivps /var/lib/milivps
```

### Updating

Run the installer of the new version. It replaces the binary and restarts MiliVPS. Your data and existing `config.txt` are kept.

### Uninstalling

```bash
sudo ./uninstall_milivps.sh
```

It stops MiliVPS and removes the service, binaries, user and group. It asks before deleting your data, config and logs.

## Quick setup

* Install Milivps by running `sudo ./install_milivps.sh`
* Run `sudo -i` then `cd /var/lib/milivps`
* Run `cd data_folder/users` If you changed the default values replace `data_folder` with your custom name.
* Create a temporary user. you can do this by running `nano temp-user` and writing this:
```
NAME=temp
AUTH=tempstartup123
TIMESTAMP=-1
ID=temp-user
LEVEL=0
```
* If you used nano save the file by pressing `Ctrl + O` then `Enter` and exit with `Ctrl + X`
* Restart milivps by running `systemctl restart milivps` or the command needed for your system.
* You can exit the root terminal by typing `exit`
* Now you can create a more secure user and delete the old one like in the following example:

<p align="center">
  <img src="media/ex1.png" alt="MiliVPS Banner" />
</p>

* And now if we check the temporary user should be gone:

<p align="center">
  <img src="media/ex2.png" alt="MiliVPS Banner" />
</p>

## Config & Data Files

>**Disclaimer:** Some of the files cannot be created with endpoints so you will need to create those files yourself. The files that you cannot create with endpoint will be marked as `OS only`.

All config and database files live inside `data_dir` (default: `data_folder`, or `/var/lib/milivps/data_folder` when installed). You can edit these manually before starting the server in config.txt.

### 1. `config.txt` (OS only)
The server reads `config.txt` from its working directory (`/var/lib/milivps/config.txt` when installed)
* **Format:** `key=value` or `key:value` (spaces around keys/values are trimmed).
* **Case:** Keys are **case-insensitive** (lowercase or uppercase both work).
* **Order:** Any order works. Unknown keys are ignored. If a key appears more than once, the **last one wins**.
* **Keys & defaults:**
  * `port` — HTTP port (default: `8087`)
  * `data_dir` — where databases live (default: `data_folder`)
  * `max_ram_users` — max users cached in RAM (default: `250`)
  * `max_ram_servers` — max servers cached in RAM (default: `2000`)


### 2. Users (`<data_dir>/users/<id>`) & Servers (`<data_dir>/servers/<id>`)
You can create these manually before startup **or** via endpoints (`/api/add_user`, `/api/add_server`).
* **Case & Order:** Keys are **case-insensitive** and order doesn't matter. Use `key=value` or `key:value`.
* **User fields:**
  * `NAME` — display name
  * `AUTH` — secret bearer token (e.g. `ak_...`)
  * `TIMESTAMP` — creation timestamp
  * `ID` — **must** match the filename
  * `LEVEL` — permission level (`0` = admin, `1` = everything except user accounts, `2` = everything except user accounts and deleting things). If `LEVEL` is missing, it defaults to `2`.
  >**Note:** The permission levels will be more complex in the future along with custom permissions for custom access levels.
* **Server fields:**
  * `NAME`, `AUTH`, `TIMESTAMP`, `ID` (must match filename)
  * `LAST_TIMESTAMP` — unix seconds of last ping (default `-1` if invalid)
  * `TYPE` — integer index matching `names/types.txt`

**Example of `user` file:**
```
NAME=username
AUTH=ak_...
TIMESTAMP=-1
ID=user_id
LEVEL=0
```

**Example of `server` file:**
```
NAME=server_name
AUTH=ak_...
TIMESTAMP=-1
ID=server_id
LAST_TIMESTAMP=-1
TYPE=0
```

### 3. Names (`<data_dir>/names/types.txt` and `levels.txt`)
Manage manually **or** via endpoints (`/api/set_name`, `/api/delete_name`, etc.).
* Plain text, **one name per line**. The line number (starting at `0`) is the ID.
* Defaults if missing:
  * `types.txt`: `vps`
  * `levels.txt`: `admin`, `manager`, `view_action`
* Empty lines are kept as empty names (whitespace is trimmed). You can only clear the name for a number, not shift the numbers—so deleted types can still be assigned by number.

**Example of `levels.txt` file:**
```
admin
manager
view_action
```

**Example of `types.txt` file:**
```
vps

```

### 4. Wake-on-LAN Configs (`<data_dir>/wake/<wake_id>`)
Manage manually **or** via endpoints.
* **Section headers are not case-sensitive.** The names are: `[Access]` and `[MacAddr]`.
* Order of sections doesn't matter, just put one entry per line under each header.
* Valid MAC formats: `AA:BB:CC:DD:EE:FF`, `AA-BB-CC-DD-EE-FF`, or `AABB.CCDD.EEFF`.

**Example of `wake` file:**
```
[access]
server_id1
[macaddr]
aa:bb:cc:dd:ee:ff
```

### 5. RAM States (`<data_dir>/states/<state_id>`) (OS only)
**Created manually in the OS only** (no endpoint to create/add new state files yet; you can only read/update values, manage access, or delete them live).
* >**Important:** Values are kept in RAM only and reset to their file defaults on every restart. Changes to the **values** made via API are **not** saved to disk. **ONLY** the `[access]` list is saved on disk after changes made via API.
* **Section headers are not case-sensitive:** `[int]`, `[bool]`, `[string]`, `[access]`.
* Order of sections doesn't matter.
* `[int]`, `[bool]` and `[string]` each hold **one** variable: the key on one line, the default value on the next. Extra lines in that section are ignored.
  * If parsing fails: `[int]` defaults to `0`, `[bool]` defaults to `false`, `[string]` defaults to `""`.
  * `[bool]` accepts `1`/`true` or `0`/`false` (**case-insensitive**).
* For `[access]`, put one `server_id` per line.
* >**Reserved key:** Don't name a state variable `access_ids_milivps`. It's used internally and will get renamed to something inappropriate :))
* > The file needs an `[access]` header (it can be empty), otherwise access changes made via API are not saved.

**Example of `state` file:**

```
[bool]
on
true
[int]
test
123
[access]
server_id1
server_id2
```

---

## Auth Header

All endpoints except `/health` require:
```
Authorization: Bearer <auth_key>
```
**`Bearer ` is case-sensitive** (capital `B`, no lowercase `b`).
Some endpoints expect a **user** `id` + user auth key, and a few expect a **server** `id` + server auth key (marked below).

---

## Endpoints

All requests and responses use JSON bodies. Success usually returns `201` (or `200` on `/health`). Common errors: `400` (`invalid_payload` / `invalid_json` / `unknown_state`/ `empty_fields`), `401` (`unauthorized` / `missing_auth` / `invalid_auth_scheme`), `403` (`Forbidden`), `404` (`Not found`), `405` (`method_not_allowed`), `500` (`internal_server_error`).

### General
| Method | Endpoint | Auth | Request Body | Response |
| :--- | :--- | :--- | :--- | :--- |
| `GET` | `/health` | None | — | `{"ok":true}` |

### Servers & Users
| Method | Endpoint | Auth | Request Body | Response |
| :--- | :--- | :--- | :--- | :--- |
| `POST` | `/api/add_server` | User | `{"id", "name", "type"}` (`type`: int) | `{"status":"ok"}` |
| `POST` | `/api/delete_server` | User | `{"id", "server_id"}` | `{"status":"ok"}` |
| `GET` | `/api/list_servers` | User | `{"id"}` | `{"servers":[...]}` |
| `POST` | `/api/add_user` | User (lvl 0) | `{"id", "name", "level"}` (`level`: int) | `{"status":"ok"}` |
| `POST` | `/api/delete_user` | User (lvl 0) | `{"id", "user_id"}` | `{"status":"ok"}` |
| `GET` | `/api/list_users` | User (lvl 0) | `{"id"}` | `{"users":[...]}` |
| `POST` | `/api/ping_yourself` | Server | `{"id"}` | `{"status":"ok"}` |
| `GET` | `/api/is_online` | Server | `{"id"}` | `{"online":true/false}` (online if pinged in last 60s) |

### Names (`name` must be `"server_type"` or `"user_type"`)
| Method | Endpoint | Auth | Request Body | Response |
| :--- | :--- | :--- | :--- | :--- |
| `POST` | `/api/set_name` | User | `{"id", "name", "number", "value"}` (`number` >= 0) | `{"status":"ok"}` |
| `POST` | `/api/delete_name` | User | `{"id", "name", "number"}` | `{"status":"ok"}` |
| `GET` | `/api/get_names_size` | User | `{"id", "name"}` | `{"size": <int>}` |
| `GET` | `/api/get_name_list` | User | `{"id", "name"}` | `{"names":[...]}` |
| `GET` | `/api/get_name` | User | `{"id", "name", "number"}` | `{"value":"..."}` |

### Wake-on-LAN
| Method | Endpoint | Auth | Request Body | Response |
| :--- | :--- | :--- | :--- | :--- |
| `POST` | `/api/make_wake_config` | User | `{"id", "access":[...], "mac":[...]}` | `{"wake_id":"..."}` |
| `POST` | `/api/add_wake_access` | User | `{"id", "wake_id", "server_id"}` | `{"status":"ok"}` |
| `POST` | `/api/remove_wake_access` | User | `{"id", "wake_id", "server_id"}` | `{"status":"ok"}` |
| `POST` | `/api/add_wake_mac` | User | `{"id", "wake_id", "mac"}` | `{"status":"ok"}` |
| `POST` | `/api/remove_wake_mac` | User | `{"id", "wake_id", "mac"}` | `{"status":"ok"}` |
| `GET` | `/api/list_mac` | Server | `{"id", "wake_id"}` | `{"mac_list":[...]}` |

### RAM States
| Method | Endpoint | Auth | Request Body | Response |
| :--- | :--- | :--- | :--- | :--- |
| `POST` | `/api/state_remove` | User | `{"id", "state_id"}` | `{"status":"ok"}` |
| `POST` | `/api/state_add_access` | User | `{"id", "state_id", "server_id"}` | `{"status":"ok"}` |
| `POST` | `/api/state_remove_access` | User | `{"id", "state_id", "server_id"}` | `{"status":"ok"}` |
| `GET` | `/api/get_state_value` | Server | `{"id", "state_id", "name"}` | `{"value": <val>}` |
| `POST` | `/api/set_state_value` | Server | `{"id", "state_id", "name", "value"}` (type must match) | `{"status":"ok"}` |

## Credits

I used mongoose for the HTTP server and nlohmann/json for handling some json data. I **didn't** use AI but I may use it in the future to run security audits on stable releases (preventing exploits from making it into final builds).