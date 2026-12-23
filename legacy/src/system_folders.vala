namespace Singularity.Apps.SystemFolders {

    public bool holds(string? path, string home) {
        if (path == null || !path.has_prefix("/")) return false;
        if (path == home || path.has_prefix(home + "/")) return false;
        if (path == "/") return true;
        if (home.has_prefix(path + "/")) return false;
        string[] parts = path.substring(1).split("/");
        switch (parts[0]) {
            case "usr": case "etc": case "boot": case "efi": case "sys": case "proc": case "dev":
            case "bin": case "sbin": case "lib": case "lib32": case "lib64": case "opt": case "root":
            case "sysroot": case "ostree":
                return true;
            case "var":
                return parts.length == 1 || (parts[1] != "home" && parts[1] != "mnt" && parts[1] != "tmp");
            case "run":
                return parts.length == 1 || (parts[1] != "media" && parts[1] != "user");
            default:
                return false;
        }
    }
}
