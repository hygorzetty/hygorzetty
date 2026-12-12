// SPDX-License-Identifier: GPL-3.0-or-later
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Drawing;
using System.IO;
using System.Text;
using System.Threading.Tasks;
using System.Windows.Forms;

internal static class Program {
    const string Usage="NEXO 1.5 Portable\r\n--install --game <pasta do jogo> --dest <pasta nova> (--zip <FULL oficial> | --download) [--channel auto|NVIDIA|AMD]";
    [STAThread]
    static int Main(string[] args) {
        if(args.Length==0) {
            Application.EnableVisualStyles();
            Application.SetCompatibleTextRenderingDefault(false);
            Application.Run(new SetupWindow());
            return 0;
        }
        try {
            Console.SetOut(new StreamWriter(Console.OpenStandardOutput(),new UTF8Encoding(false)){AutoFlush=true});
            Console.SetError(new StreamWriter(Console.OpenStandardError(),new UTF8Encoding(false)){AutoFlush=true});
            if(args.Length==1 && (args[0]=="--help" || args[0]=="/?")) {Console.WriteLine(Usage);return 0;}
            if(args[0]!="--install") throw new ArgumentException(Usage);
            bool online=false;
            var values=new Dictionary<string,string>(StringComparer.OrdinalIgnoreCase);
            for(int i=1;i<args.Length;i++) {
                string k=args[i];
                if(k=="--download" && !online) {online=true;continue;}
                if((k!="--game" && k!="--dest" && k!="--zip" && k!="--channel") || i+1>=args.Length || values.ContainsKey(k)) throw new ArgumentException(Usage);
                string v=args[++i];
                if(string.IsNullOrWhiteSpace(v)||v.StartsWith("--"))throw new ArgumentException(Usage);
                values.Add(k,v);
            }
            if(!values.ContainsKey("--game")||!values.ContainsKey("--dest"))throw new ArgumentException(Usage);
            string zip,channel;
            values.TryGetValue("--zip",out zip);
            if(!values.TryGetValue("--channel",out channel))channel="auto";
            Console.WriteLine(Install.Run(values["--game"],values["--dest"],zip,channel,online,Console.WriteLine));
            return 0;
        }catch(Exception ex){Console.Error.WriteLine(ex.Message);return 1;}
    }
}

internal sealed class SetupWindow:Form {
    readonly TextBox game=new TextBox(),dest=new TextBox(),zip=new TextBox();
    readonly ComboBox channel=new ComboBox();
    readonly CheckBox download=new CheckBox();
    readonly Label status=new Label();
    readonly Button action=new Button(),browseZip=new Button();
    readonly TableLayoutPanel table=new TableLayoutPanel();
    bool working; string published;
    internal SetupWindow() {
        Text="NEXO 1.5 Portable";StartPosition=FormStartPosition.CenterScreen;
        Font=new Font("Segoe UI",10); AutoScaleMode=AutoScaleMode.Dpi;
        ClientSize=new Size(655,400);MinimumSize=new Size(630,425);
        table.Dock=DockStyle.Fill;table.Padding=new Padding(15);table.ColumnCount=3;
        table.ColumnStyles.Add(new ColumnStyle(SizeType.Absolute,125));
        table.ColumnStyles.Add(new ColumnStyle(SizeType.Percent,100));
        table.ColumnStyles.Add(new ColumnStyle(SizeType.Absolute,100));
        Controls.Add(table);
        var info=new Label { Text="Selecione os arquivos do título e uma pasta nova para o NEXO e seus dados.",Dock=DockStyle.Fill,AutoSize=true };
        table.Controls.Add(info,0,0);table.SetColumnSpan(info,3);
        AddPath(1,"Pasta do jogo",game,()=>PickGame());
        AddPath(2,"Instalar em",dest,()=>PickParent());
        dest.Text=Install.DefaultRoot;
        AddLabel("Motor",3);
        channel.DropDownStyle=ComboBoxStyle.DropDownList;
        channel.Items.AddRange(new object[]{"auto","NVIDIA","AMD"});channel.SelectedIndex=0;
        channel.Dock=DockStyle.Fill;table.Controls.Add(channel,1,3);
        download.Text="Baixar o pacote FULL oficial do GitHub";download.AutoSize=true;
        table.Controls.Add(download,1,4);table.SetColumnSpan(download,2);
        AddLabel("ZIP FULL 1.3.0",5);zip.Dock=DockStyle.Fill;table.Controls.Add(zip,1,5);
        browseZip.Text="Procurar…";browseZip.Dock=DockStyle.Fill;
        browseZip.Click+=(s,e)=>{using(var dlg=new OpenFileDialog{Filter="Arquivo ZIP (*.zip)|*.zip",CheckFileExists=true})
            if(dlg.ShowDialog(this)==DialogResult.OK)zip.Text=dlg.FileName;};
        table.Controls.Add(browseZip,2,5);
        download.CheckedChanged+=(s,e)=>{zip.Enabled=browseZip.Enabled=!download.Checked;};
        var source=new LinkLabel{Text="Pacotes oficiais, componentes e licença do motor",AutoSize=true};
        source.LinkClicked+=(s,e)=>{try{Process.Start(new ProcessStartInfo(Install.Release){UseShellExecute=true});}catch(Exception ex){status.Text=ex.Message;}};
        table.Controls.Add(source,1,6);table.SetColumnSpan(source,2);
        status.Dock=DockStyle.Fill;status.AutoSize=true;status.Text="O menu poderá ser aberto após a conferência dos arquivos.";
        table.Controls.Add(status,0,7);table.SetColumnSpan(status,3);
        action.Text="Instalar";action.AutoSize=true;action.Anchor=AnchorStyles.Bottom|AnchorStyles.Right;
        table.Controls.Add(action,1,8);table.SetColumnSpan(action,2);action.Click+=(s,e)=>Proceed();
        FormClosing+=(s,e)=>{if(working){e.Cancel=true;status.Text="Aguarde o término da instalação antes de fechar."; }};
    }
    void AddLabel(string text,int row) {table.Controls.Add(new Label{Text=text,AutoSize=true,Anchor=AnchorStyles.Left},0,row);}
    void AddPath(int row,string label,TextBox box,Action click) {
        AddLabel(label,row);box.Dock=DockStyle.Fill;table.Controls.Add(box,1,row);
        var button=new Button{Text="Procurar…",Dock=DockStyle.Fill};button.Click+=(s,e)=>click();table.Controls.Add(button,2,row);
    }
    void PickGame() {
        using(var d=new FolderBrowserDialog{Description="Pasta onde estão game_scarlett_master.exe e os arquivos .rpf",ShowNewFolderButton=false})
            if(d.ShowDialog(this)==DialogResult.OK)game.Text=d.SelectedPath;
    }
    void PickParent() {
        using(var d=new FolderBrowserDialog{Description="O NEXO será criado em uma nova subpasta NEXO-1.5-Portable"})
            if(d.ShowDialog(this)==DialogResult.OK)dest.Text=Path.Combine(d.SelectedPath,"NEXO-1.5-Portable");
    }
    async void Proceed() {
        if(working)return;
        if(published!=null) {
            try {Process.Start(new ProcessStartInfo(published){UseShellExecute=false,WorkingDirectory=Path.GetDirectoryName(published)});Close();}
            catch(Exception ex){status.Text=ex.Message;}return;
        }
        string g=game.Text.Trim(),d=dest.Text.Trim(),z=download.Checked?null:zip.Text.Trim(),c=(string)channel.SelectedItem;
        bool network=download.Checked;
        working=true;
        foreach(Control ctrl in table.Controls) if(ctrl!=status)ctrl.Enabled=false;
        try {
            published=await Task.Run(()=>Install.Run(g,d,z,c,network,message=>BeginInvoke((Action)(()=>status.Text=message))));
            action.Text="Abrir o menu";status.Text="Pronto. O menu está em "+published;
        } catch(Exception ex){status.Text=ex.Message;}
        finally {
            working=false;
            foreach(Control ctrl in table.Controls)ctrl.Enabled=published==null||ctrl==action||ctrl==status;
            if(published==null)zip.Enabled=browseZip.Enabled=!download.Checked;
        }
    }
}
