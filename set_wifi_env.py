Import("env")

defines = []
try:
    with open("wifi.env") as f:
        for line in f:
            line = line.strip()
            if line and not line.startswith("#"):
                key, value = line.split("=", 1)
                value = value.strip().strip('"').strip("'")
                defines.append((key, f'\\"{value}\\"'))
    env.Append(CPPDEFINES=defines)
    print("Loaded WiFi credentials from wifi.env")
except FileNotFoundError:
    print("Warning: wifi.env not found, building without WiFi credentials")
