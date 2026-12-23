namespace Singularity.Apps.Files.Tests {

const string HOME = "/var/home/user";

void test_root_and_system () {
    assert (SystemFolders.holds ("/", HOME));
    assert (SystemFolders.holds ("/usr", HOME));
    assert (SystemFolders.holds ("/etc/ssh", HOME));
    assert (SystemFolders.holds ("/boot", HOME));
    assert (SystemFolders.holds ("/var/lib", HOME));
    assert (SystemFolders.holds ("/run", HOME));
}

void test_user_places () {
    assert (!SystemFolders.holds (HOME, HOME));
    assert (!SystemFolders.holds (HOME + "/Documents", HOME));
    assert (!SystemFolders.holds ("/var", HOME));
    assert (!SystemFolders.holds ("/var/home", HOME));
    assert (!SystemFolders.holds ("/run/media/user/Disk", HOME));
    assert (!SystemFolders.holds ("/media/Disk", HOME));
    assert (!SystemFolders.holds ("/tmp", HOME));
    assert (!SystemFolders.holds ("/var/tmp", HOME));
    assert (!SystemFolders.holds (null, HOME));
    assert (!SystemFolders.holds ("/home/other", "/home/user"));
    assert (SystemFolders.holds ("/var", "/home/user"));
}

int main (string[] args) {
    Test.init (ref args);
    Test.add_func ("/system-folders/root-and-system", test_root_and_system);
    Test.add_func ("/system-folders/user-places", test_user_places);
    return Test.run ();
}
}
