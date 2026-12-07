namespace Singularity.Apps.Files {

    [DBus (name = "dev.sinty.Collab.Folder1")]
    public class FolderCollabBus : Object {
        private unowned Singularity.Apps.FilesApp app;

        public FolderCollabBus(Singularity.Apps.FilesApp app) {
            this.app = app;
        }

        public void receive(string title, string payload, string from) throws Error {
            throw new IOError.NOT_SUPPORTED("folders are shared live");
        }

        public void join(string session, string title, string snapshot, string role, string from) throws Error {
            app.join_shared_folder(session, title, snapshot, role, from);
        }
    }
}
