// Exercises the production rollback against disposable, newly created Git fixtures.
#define wmain MayaWorkerEntryForTest
#include "../worker.cpp"
#undef wmain
#include "mobile_devices.h"
#include <cassert>
namespace fs=std::filesystem;
static void FixtureWrite(const fs::path &repo,const fs::path &backup,const char *name,const std::string &value) {
    auto file=repo/name;
    if(fs::exists(file)) {
        fs::create_directories(backup);
        auto copy=backup/(fs::path(name).wstring()+L"-"+std::to_wstring(GetTickCount64())+L"-"+std::to_wstring(GetCurrentProcessId()));
        if(!fs::copy_file(file,copy,fs::copy_options::none) || !ByteFilesEqual(file,copy))
            throw std::runtime_error("Fixture backup failed.");
    }
    std::ofstream out(file,std::ios::binary|std::ios::trunc); out<<value; out.close();
    if(!out) throw std::runtime_error("Fixture write failed.");
}
static std::string FixtureRead(const fs::path &file) {
    std::ifstream in(file,std::ios::binary); return {std::istreambuf_iterator<char>(in),{}};
}
static void CheckRollback(const fs::path &base,bool changed) {
    const auto repo=base/L"repo", saved=base/L"file-backups";
    if(fs::exists(base)) throw std::runtime_error("Fixture path already exists.");
    fs::create_directories(repo);
    Git(repo,L"init -b fixture");
    Git(repo,L"config user.name Fixture"); Git(repo,L"config user.email fixture@example.invalid");
    Git(repo,L"config commit.gpgsign false"); Git(repo,L"config core.autocrlf false");
    FixtureWrite(repo,saved,"release.txt","old\n"); FixtureWrite(repo,saved,"local.txt","base\n");
    Git(repo,L"add -- release.txt local.txt"); Git(repo,L"commit -m baseline");
    OfflineUpdateBackups b;
    b.originalHead=MayaUpdateObjectId(Git(repo,L"rev-parse HEAD"));
    b.originalRef=Git(repo,L"rev-parse --symbolic-full-name HEAD");
    FixtureWrite(repo,saved,"release.txt","new\n"); Git(repo,L"add -- release.txt"); Git(repo,L"commit -m target");
    b.targetHead=MayaUpdateObjectId(Git(repo,L"rev-parse HEAD"));
    Git(repo,L"read-tree -u -m "+Wide(b.targetHead)+L" "+Wide(b.originalHead));
    Git(repo,L"update-ref HEAD "+Wide(b.originalHead)+L" "+Wide(b.targetHead));
    FixtureWrite(repo,saved,"local.txt","staged\n"); Git(repo,L"add -- local.txt");
    FixtureWrite(repo,saved,"local.txt","unstaged\n");
    b.originalSnapshot=MayaUpdateObjectId(Git(repo,L"stash create"));
    Git(repo,L"stash store --message \"fixture original\" "+Wide(b.originalSnapshot));
    Git(repo,L"stash push --message \"fixture temporary\"");
    Git(repo,L"read-tree -u -m "+Wide(b.originalHead)+L" "+Wide(b.targetHead));
    Git(repo,L"update-ref HEAD "+Wide(b.targetHead)+L" "+Wide(b.originalHead));
    Git(repo,L"stash apply --index "+Wide(b.originalSnapshot));
    b.expectedIndex=MayaUpdateObjectId(Git(repo,L"write-tree"));
    b.expectedWork=MayaUpdateObjectId(Git(repo,L"rev-parse "+Wide(MayaUpdateObjectId(Git(repo,L"stash create")))+L"^{tree}"));
    CheckMayaGitRollbackCheckpoint(repo,b);
    if(changed) {
        FixtureWrite(repo,saved,"local.txt","new user edit\n");
        bool preflightRefused=false; try { CheckMayaGitRollbackCheckpoint(repo,b); } catch(const std::exception &) { preflightRefused=true; }
        if(!preflightRefused) throw std::runtime_error("Changed checkout was not rejected by preflight.");
        bool refused=false; try { RollbackGitMaya(repo,b); } catch(const std::exception &) { refused=true; }
        if(!refused || FixtureRead(repo/L"local.txt")!="new user edit\n" ||
           MayaUpdateObjectId(Git(repo,L"rev-parse HEAD"))!=b.targetHead)
            throw std::runtime_error("Changed checkout was not protected.");
    } else {
        RollbackGitMaya(repo,b);
        if(!MayaOriginalCheckoutMatches(repo,b) || FixtureRead(repo/L"release.txt")!="old\n" ||
           FixtureRead(repo/L"local.txt")!="unstaged\n" ||
           Git(repo,L"show :local.txt")!="staged\n")
            throw std::runtime_error("Original staged and working changes were not restored.");
    }
}
static void CheckArchiveBoundary(const fs::path &base) {
    if(fs::exists(base)) throw std::runtime_error("Archive fixture path already exists.");
    const auto old=base/L"old", next=base/L"next", root=base/L"installed", saved=base/L"file-backups";
    fs::create_directories(old); fs::create_directories(next); fs::create_directories(root);
    for(const auto &dir:{old,root}) {
        FixtureWrite(dir,saved,"VERSION","1.0\n");
        FixtureWrite(dir,saved,"source.txt","old\n");
    }
    FixtureWrite(next,saved,"VERSION","1.1\n");
    FixtureWrite(next,saved,"source.txt","new\n");
    const auto rejected=base/L"rejected-backup";
    bool called=false, backupsVerified=false, refused=false;
    try {
        MayaBootstrapApplyArchiveUpdate(root,old,next,rejected,false,[&] {
            called=true;
            if(!ByteFilesEqual(root/L"source.txt",rejected/L"source.txt") ||
               !ByteFilesEqual(root/L"VERSION",rejected/L"VERSION"))
                throw std::runtime_error("Archive backups were not verified before the boundary.");
            backupsVerified=true;
            throw std::runtime_error("Simulated independent failure.");
        });
    } catch(const MayaBootstrapArchiveUpdateFailure &e) { refused=e.sourceRestored; }
    if(!called || !backupsVerified || !refused || FixtureRead(root/L"source.txt")!="old\n" || FixtureRead(root/L"VERSION")!="1.0\n")
        throw std::runtime_error("Archive preflight modified the installed source.");
    bool accepted=false, prepared=false;
    MayaBootstrapApplyArchiveUpdate(root,old,next,base/L"accepted-backup",false,[&] {
        if(!prepared) throw std::runtime_error("Archive stop preceded preparation.");
        accepted=true;
    },[&] { prepared=true; });
    if(!accepted || FixtureRead(root/L"source.txt")!="new\n" || FixtureRead(root/L"VERSION")!="1.1\n")
        throw std::runtime_error("Archive update did not apply after the boundary.");
    const auto changing=base/L"changing"; fs::create_directories(changing);
    FixtureWrite(changing,saved,"VERSION","1.0\n"); FixtureWrite(changing,saved,"source.txt","old\n");
    bool stopped=false, protectedEdit=false;
    try {
        MayaBootstrapApplyArchiveUpdate(changing,old,next,base/L"changing-backup",false,[&] { stopped=true; },[&] {
            FixtureWrite(changing,saved,"source.txt","external edit\n");
        });
    } catch(const MayaBootstrapArchiveUpdateFailure &) { protectedEdit=true; }
    if(stopped || !protectedEdit || FixtureRead(changing/L"source.txt")!="external edit\n")
        throw std::runtime_error("Archive update stopped Maya or overwrote an external edit.");
}
int wmain(int argc,wchar_t **argv) {
    try {
        if(argc!=2) return 2;
        fs::path base=argv[1]; CheckRollback(base/L"restore",false); CheckRollback(base/L"refuse",true); CheckArchiveBoundary(base/L"archive");
        Json devices=Json::array(); const std::string first(64,'A'), second(64,'B');
        maya_devices::Register(devices,first,"Fixture phone"); maya_devices::Register(devices,first,"Fixture phone");
        maya_devices::Register(devices,second,"Second phone");
        if(devices.size()!=2 || !maya_devices::Authorized(devices,first) ||
           maya_devices::Authorized(devices,std::string(64,'0'))) throw std::runtime_error("Device registration failed.");
        devices.erase(devices.begin());
        if(maya_devices::Authorized(devices,first) || !maya_devices::Authorized(devices,second))
            throw std::runtime_error("Device revocation failed.");
        bool invalid=false; try { maya_devices::Register(devices,"invalid","Bad"); } catch(...) { invalid=true; }
        if(!invalid) throw std::runtime_error("Invalid device token was accepted.");
        std::cout<<"Production rollback passed: staged/unstaged restoration, changed-checkout preflight and refusal. Device registration and revocation passed.\n"; return 0;
    } catch(const std::exception &e) { std::cerr<<e.what()<<"\n"; return 1; }
}
