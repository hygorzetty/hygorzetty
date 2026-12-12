// SPDX-License-Identifier: GPL-3.0-or-later
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Globalization;
using System.IO;
using System.IO.Compression;
using System.Linq;
using System.Management;
using System.Net;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Security.Cryptography;
using System.Text;
using System.Threading;
using System.Windows.Forms;
using System.Xml;
using Microsoft.Win32.SafeHandles;
[assembly: AssemblyTitle("NEXO Portable - Instalação")]
[assembly: AssemblyProduct("NEXO 1.5 Portable")]
[assembly: AssemblyVersion("1.5.0.0")]
[assembly: AssemblyFileVersion("1.5.0.0")]

internal sealed class Package {
    public readonly string Channel, File, ZipHash, EngineHash;
    public Package(string c,string f,string z,string e) {Channel=c; File=f; ZipHash=z; EngineHash=e;}
    public string URL {get {return "https://github.com/larpcity/larp/releases/download/v1.3.0/"+File;}}
}

internal static class Install {
    internal const string Release="https://github.com/larpcity/larp/releases/tag/v1.3.0";
    internal static readonly Package[] Known = {
        new Package("NVIDIA","larp-v1.3.0-windows-FULL.zip","4B8E5AA91FEB90FF199679624EFEF402DC9864D11773533FC7D075D734873BE7","486050EC3B81A4688138F298DB549116249FFE67E558EEB55B51638903C4115C"),
        new Package("AMD","larp-v1.3.0-amd-windows-amd-FULL.zip","E767D83F171E1FBBE5526382F6FC766B973D24FCB01E4C45D59FA1BDEA256F73","31DC46A7A7C46732B7B8BCA0A7E2EFE91008FC9C763ECA566B15E85564D41E4B")
    };
    internal static readonly string DefaultRoot=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),"NEXO-1.5-Portable");
    internal static string Digest(Stream input) {
        using(var a=SHA256.Create()) return BitConverter.ToString(a.ComputeHash(input)).Replace("-","");
    }
    internal static string Digest(string path) {using(var f=File.OpenRead(path)) return Digest(f);}
    internal static string Root(string value) {
        var path=Path.GetFullPath(value).TrimEnd(Path.DirectorySeparatorChar);
        if(path.Length<4 || path[1]!=':' || path[2]!='\\' || path.IndexOfAny(new[]{'\r','\n','\0'})>=0) throw new IOException("Escolha uma pasta específica em disco local.");
        return path;
    }
    internal static bool Inside(string a,string b) {
        return string.Equals(a,b,StringComparison.OrdinalIgnoreCase)||a.StartsWith(b+"\\",StringComparison.OrdinalIgnoreCase);
    }
    static string ReadTitleId(string game) {
        string path=Path.Combine(game,"MicrosoftGame.config");
        if(!File.Exists(path))return "00000000";
        var doc=new XmlDocument();doc.XmlResolver=null;
        var settings=new XmlReaderSettings { DtdProcessing=DtdProcessing.Prohibit, XmlResolver=null, MaxCharactersInDocument=4194304 };
        using(var reader=XmlReader.Create(path,settings))doc.Load(reader);
        var node=doc.SelectSingleNode("/*[local-name()='Game']/*[local-name()='TitleId']");
        if(node==null)return "00000000";
        string raw=node.InnerText.Trim();uint value;
        if(raw.Length==0||raw.Length>8||!UInt32.TryParse(raw,NumberStyles.AllowHexSpecifier,CultureInfo.InvariantCulture,out value))throw new IOException("TitleId inválido no manifesto do jogo.");
        return value.ToString("X8",CultureInfo.InvariantCulture);
    }
    [DllImport("kernel32.dll",CharSet=CharSet.Unicode,SetLastError=true)]
    static extern SafeFileHandle CreateFile(string path,uint access,uint share,IntPtr security,uint creation,uint flags,IntPtr template);
    [DllImport("kernel32.dll",CharSet=CharSet.Unicode,SetLastError=true)]
    static extern uint GetFinalPathNameByHandle(SafeFileHandle file,StringBuilder path,uint capacity,uint flags);
    static string PhysicalDirectory(string input) {
        // O caminho curto ou a junção de origem pode nomear a mesma instalação real.
        using(var handle=CreateFile(input,0,7,IntPtr.Zero,3,0x02000000,IntPtr.Zero)) {
            if(handle.IsInvalid)throw new IOException("Pasta inacessível: "+input);
            var path=new StringBuilder(32768);
            uint size=GetFinalPathNameByHandle(handle,path,(uint)path.Capacity,0);
            if(size==0||size>=path.Capacity)throw new IOException("Não foi possível identificar a pasta física: "+input);
            return path.ToString().TrimEnd('\\');
        }
    }
    static string PhysicalTarget(string path) {
        var parts=new Stack<string>();
        var dir=new DirectoryInfo(path);
        while(!dir.Exists) {
            parts.Push(dir.Name);
            dir=dir.Parent;
            if(dir==null)throw new IOException("O volume do destino não está disponível.");
        }
        string full=PhysicalDirectory(dir.FullName);
        foreach(string component in parts)full=full+"\\"+component;
        return full;
    }
    static void WithoutLinks(string path) {
        for(var d=new DirectoryInfo(path);d!=null;d=d.Parent)
            if((d.Exists || File.Exists(d.FullName)) && (File.GetAttributes(d.FullName)&FileAttributes.ReparsePoint)!=0)
                throw new IOException("Este caminho contém um redirecionamento: "+d.FullName);
    }
    // A tentativa usa um dispositivo transitório no adaptador padrão real.
    [DllImport("d3d12.dll",ExactSpelling=true)]
    static extern int D3D12CreateDevice(IntPtr adapter,int feature,ref Guid iid,out IntPtr device);
    static void CheckPlatform() {
        if(!Environment.Is64BitProcess || Environment.OSVersion.Platform!=PlatformID.Win32NT) throw new IOException("É necessário Windows x64.");
        Guid iid=new Guid("189819f1-1db6-4b57-be54-1821339b85f7"); IntPtr device;
        int hr=D3D12CreateDevice(IntPtr.Zero,0xb000,ref iid,out device);
        if(device!=IntPtr.Zero) Marshal.Release(device);
        if(hr<0) throw new IOException("Não foi possível criar o dispositivo Direct3D 12: 0x"+hr.ToString("X8"));
    }
    static string AutoChannel() {
        var choices=new HashSet<string>(StringComparer.OrdinalIgnoreCase);
        using(var q=new ManagementObjectSearcher("SELECT PNPDeviceID FROM Win32_VideoController"))
        using(var list=q.Get()) foreach(ManagementObject m in list) using(m) {
            string id=Convert.ToString(m["PNPDeviceID"]).ToUpperInvariant();
            if(id.Contains("VEN_10DE")) choices.Add("NVIDIA");
            if(id.Contains("VEN_1002")) choices.Add("AMD");
        }
        if(choices.Count!=1) throw new IOException("A GPU não determina um único canal. Selecione NVIDIA ou AMD compatível com o computador.");
        return choices.Single();
    }
    internal static string Run(string game,string dest,string zip,string channel,bool online,Action<string> status) {
        string gamePath=Root(game), target=Root(dest);
        WithoutLinks(target);
        if(Inside(target,gamePath)||Inside(gamePath,target)) throw new IOException("Escolha um destino separado da pasta do jogo.");
        for(var directory=new DirectoryInfo(target);directory!=null;directory=directory.Parent) {
            if(directory.Exists && File.Exists(Path.Combine(directory.FullName,"nexo-portable.ini")))
                throw new IOException("Escolha um destino fora da instalação portátil existente em "+directory.FullName);
        }
        string local=Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData);
        foreach(string protectedName in new[]{"NEXO","NEXO-1.3-Portable","NEXO-1.4","NEXO-1.4-Portable","VICTORY-PLAY-020"}) {
            string existing=Path.Combine(local,protectedName);
            if(Inside(target,existing)||Inside(existing,target)) throw new IOException("O destino coincide com uma instalação anterior.");
        }
        string title=Path.Combine(gamePath,"game_scarlett_master.exe");
        if(!File.Exists(title) || new FileInfo(title).Length==0 || !Directory.EnumerateFiles(gamePath,"*.rpf",SearchOption.TopDirectoryOnly).Any(p=>new FileInfo(p).Length>0))
            throw new IOException("Selecione a pasta com game_scarlett_master.exe e os arquivos .rpf.");
        string physicalGame=PhysicalDirectory(gamePath),physicalTarget=PhysicalTarget(target);
        if(Inside(physicalTarget,physicalGame)||Inside(physicalGame,physicalTarget))throw new IOException("Escolha um destino fisicamente separado da pasta do jogo.");
        if(File.Exists(target)||Directory.Exists(target)) throw new IOException("O destino já existe. Escolha uma pasta nova para preservar dados e cache.");
        if(online==!string.IsNullOrEmpty(zip)) throw new ArgumentException("Escolha exatamente um ZIP local ou o download oficial.");
        Package selected=null;
        if(!string.Equals(channel,"auto",StringComparison.OrdinalIgnoreCase) || online) {
            string which=string.Equals(channel,"auto",StringComparison.OrdinalIgnoreCase)?AutoChannel():channel;
            selected=Known.FirstOrDefault(x=>x.Channel.Equals(which,StringComparison.OrdinalIgnoreCase));
            if(selected==null) throw new ArgumentException("Canal inválido. Use auto, NVIDIA ou AMD.");
        }
        CheckPlatform();
        string parent=Path.GetDirectoryName(target);
        Directory.CreateDirectory(parent);
        // Um arquivo único no mesmo volume protege o nome temporário e as tentativas concorrentes.
        string mutexName;
        using(var key=new MemoryStream(Encoding.UTF8.GetBytes(target.ToUpperInvariant()))) mutexName="Local\\NEXO15-Setup-"+Digest(key);
        using(var gate=new Mutex(false,mutexName)) {
            bool locked=false;
            try {
                try {locked=gate.WaitOne(0);} catch(AbandonedMutexException) {locked=true;}
                if(!locked) throw new IOException("Há outra instalação para o mesmo destino.");
                if(Directory.Exists(target)||File.Exists(target)) throw new IOException("Destino já ocupado.");
                return BuildAndPublish(parent,target,title,gamePath,zip,selected,online,status);
            } finally { if(locked) gate.ReleaseMutex(); }
        }
    }
    static string BuildAndPublish(string parent,string target,string title,string gamePath,string zip,Package selected,bool online,Action<string> status) {
        string temp=Path.Combine(parent,".nexo15-"+Guid.NewGuid().ToString("N"));
        if(Directory.Exists(temp)||File.Exists(temp)) throw new IOException("Pasta temporária ocupada.");
        Directory.CreateDirectory(temp);
        try {
            string zipPath;
            if(online) {
                status("Baixando o FULL oficial "+selected.Channel+"…");
                zipPath=Path.Combine(temp,"pacote.download");
                long limit=160L*1024*1024;
                ServicePointManager.SecurityProtocol|=SecurityProtocolType.Tls12;
                var req=(HttpWebRequest)WebRequest.Create(selected.URL);
                req.Timeout=60000; req.ReadWriteTimeout=60000; req.UserAgent="NEXO/1.5"; req.MaximumAutomaticRedirections=6;
                using(var response=(HttpWebResponse)req.GetResponse()) {
                    if(response.ResponseUri.Scheme!="https" || response.ContentLength>limit) throw new IOException("Resposta de download incompatível.");
                    using(var remote=response.GetResponseStream()) using(var local=new FileStream(zipPath,FileMode.CreateNew,FileAccess.Write,FileShare.None)) {
                        byte[] buffer=new byte[65536]; int got; long count=0;
                        while((got=remote.Read(buffer,0,buffer.Length))!=0) {count+=got;if(count>limit)throw new IOException("FULL excedeu o limite de tamanho.");local.Write(buffer,0,got);}
                    }
                }
            } else zipPath=Path.GetFullPath(zip);
            status("Conferindo SHA-256 do FULL…");
            using(var input=new FileStream(zipPath,FileMode.Open,FileAccess.Read,FileShare.Read)) {
                if(input.Length<=0 || input.Length>160L*1024*1024) throw new IOException("O arquivo não tem tamanho compatível com um FULL v1.3.0.");
                string digest=Digest(input);input.Position=0;
                var identified=Known.SingleOrDefault(x=>x.ZipHash==digest);
                if(identified==null || (selected!=null && selected!=identified)) throw new IOException("O SHA-256 do ZIP não corresponde ao FULL oficial escolhido.");
                selected=identified;
                status("Instalando motor "+selected.Channel+" em uma pasta privada…");
                using(var arc=new ZipArchive(input,ZipArchiveMode.Read,true)) Extract(arc,temp);
            }
            if(online) File.Delete(zipPath);
            string engine=Path.Combine(temp,"Larp","bin","larp.exe");
            if(Digest(engine)!=selected.EngineHash)throw new IOException("O hash do executável do motor não confere.");
            foreach(string relative in new[]{@"Larp\bin\D3D12\D3D12Core.dll",@"Larp\bin\msvcp140.dll",@"Larp\bin\vcruntime140.dll",@"Larp\bin\vcruntime140_1.dll",@"Larp\LICENSE.txt",@"Larp\BUILD.txt"}) {
                var f=new FileInfo(Path.Combine(temp,relative));if(!f.Exists||f.Length<=0) throw new IOException("Componente incompleto: "+relative);
            }
            foreach(string name in new[]{"dlss","fsr","shader-replace"}) {
                string sub=Path.Combine(temp,"Larp","bin",name);
                if(!Directory.Exists(sub)||!Directory.EnumerateFiles(sub,"*",SearchOption.AllDirectories).Any())throw new IOException("Componente ausente: "+name);
            }
            string app=Path.Combine(temp,"NEXO.exe");
            WriteResource("NEXO.exe",app);
            if(Digest(app)!=BuildPins.Launcher)throw new IOException("O lançador embutido não corresponde ao manifesto do instalador.");
            WriteResource("COPYING-NEXO.txt",Path.Combine(temp,"COPYING-NEXO.txt"));
            foreach(string rel in new[]{@"Dados\Data",@"Dados\Cache",@"Dados\Sessions"})Directory.CreateDirectory(Path.Combine(temp,rel));
            string ini=string.Join("\r\n", new[]{"[Portable]","Version=1.5","GameDir="+gamePath,"GameExe="+title,"TitleId="+ReadTitleId(gamePath),@"Runtime=Larp\bin\larp.exe","EngineSHA256="+selected.EngineHash,"Channel="+selected.Channel,@"Data=Dados\Data",@"Cache=Dados\Cache",@"Sessions=Dados\Sessions","Console=series-s",""});
            File.WriteAllText(Path.Combine(temp,"nexo-portable.ini"),ini,Encoding.Unicode);
            File.WriteAllText(Path.Combine(temp,"Larp","game-dir.txt"),gamePath+"\r\n",new UTF8Encoding(true));
            File.WriteAllLines(Path.Combine(temp,"INSTALACAO.txt"),new[]{"NEXO 1.5 Portable","Jogar: abra NEXO.exe nesta pasta.","Canal instalado: "+selected.Channel,"Fonte do FULL: "+Release,"SHA-256 do FULL: "+selected.ZipHash,"SHA-256 do motor: "+selected.EngineHash,"SHA-256 de NEXO.exe: "+BuildPins.Launcher,"Dados pessoais: Dados. Guarde esta pasta para preservar suas partidas.","Recuperação: feche a candidata normalmente. Abra o NEXO anterior ou seu lançador principal. Esta instalação é paralela.","Licença do NEXO: COPYING-NEXO.txt. Consulte também Larp\\LICENSE.txt e os termos dos fornecedores das bibliotecas do FULL."},new UTF8Encoding(true));
            Directory.Move(temp,target);
            return Path.Combine(target,"NEXO.exe");
        } finally {
            if (Directory.Exists(temp)) RemoveOwnedStage(parent,temp);
        }
    }
    static void WriteResource(string resource,string path) {
        using(var input=Assembly.GetExecutingAssembly().GetManifestResourceStream(resource)) {
            if(input==null) throw new IOException("Instalador incompleto: "+resource);
            using(var output=new FileStream(path,FileMode.CreateNew,FileAccess.Write,FileShare.None))input.CopyTo(output);
        }
    }
    static void Extract(ZipArchive arc,string root) {
        long total=0;
        if(arc.Entries.Count>2000)throw new IOException("FULL contém itens demais.");
        foreach(var item in arc.Entries) {
            string name=item.FullName;
            if(!name.StartsWith("Larp/",StringComparison.Ordinal)||name.IndexOfAny(new[]{'\\',':','\0'})>=0)throw new IOException("Entrada fora do pacote Larp.");
            var parts=name.TrimEnd('/').Split('/');
            if(parts.Any(x=>x.Length==0||x=="."||x==".."))throw new IOException("Caminho de ZIP inválido.");
            string file=Path.GetFullPath(Path.Combine(root,name.Replace('/','\\')));
            if(!Inside(file,root)||file.Equals(root,StringComparison.OrdinalIgnoreCase))throw new IOException("Destino fora da pasta temporária.");
            if(name.EndsWith("/")){Directory.CreateDirectory(file);continue;}
            total=checked(total+item.Length);if(total>1024L*1024*1024)throw new IOException("Limite do conteúdo expandido excedido.");
            Directory.CreateDirectory(Path.GetDirectoryName(file));
            using(var input=item.Open())using(var output=new FileStream(file,FileMode.CreateNew,FileAccess.Write,FileShare.None)){input.CopyTo(output);if(output.Length!=item.Length)throw new IOException("Entrada incompleta: "+name);}
        }
    }
    static void RemoveOwnedStage(string parent,string stage) {
        string full=Path.GetFullPath(stage);
        Guid id;string name=Path.GetFileName(full);
        if(!string.Equals(Path.GetDirectoryName(full),parent,StringComparison.OrdinalIgnoreCase)||!name.StartsWith(".nexo15-",StringComparison.Ordinal)||!Guid.TryParseExact(name.Substring(8),"N",out id))
            throw new IOException("O resíduo de instalação requer inspeção em "+full);
        WithoutLinks(full);
        RemoveTree(full);
    }
    static void RemoveTree(string path) {
        foreach(var f in Directory.EnumerateFiles(path)) File.Delete(f);
        foreach(var dir in Directory.EnumerateDirectories(path)) {
            if((File.GetAttributes(dir)&FileAttributes.ReparsePoint)!=0) Directory.Delete(dir);else RemoveTree(dir);
        }
        Directory.Delete(path);
    }
}

