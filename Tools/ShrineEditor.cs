using System;
using System.IO;
using System.Text;
using System.Globalization;
using System.Linq;
using System.Collections.Generic;
using System.Windows.Forms;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
using System.Reflection;

class ShrineEditor : Form
{
    static CultureInfo inv = CultureInfo.InvariantCulture;
    static string root = AppDomain.CurrentDomain.BaseDirectory;
    const string Rel = @"Content\ShrineDialogue\DarkShrine.txt";
    static string project = Path.Combine(root, @"DarkCloudRebirth UE File",Rel);
    static string build = Path.Combine(root,@"Distribution\Latest Game\Windows\DarkCloudRebirth",Rel);
    static string local = Path.Combine(root,@"DarkCloudRebirth",Rel);
    static Color ink = Color.FromArgb(244,235,216), gold = Color.FromArgb(235,193,114), field = Color.FromArgb(45,41,55);
    readonly List<string[]> cues = new List<string[]>();
    readonly Dictionary<string,string> versions = new Dictionary<string,string>();
    readonly ListBox list = new ListBox();
    readonly TextBox[] edit = new TextBox[8];
    readonly Label status = new Label(),counter = new Label();
    readonly PictureBox panel = new PictureBox();
    readonly Dictionary<char,int> index = new Dictionary<char,int>();
    readonly Dictionary<char,double> widths = new Dictionary<char,double>();
    readonly Timer anim = new Timer { Interval=24 };
    readonly System.Diagnostics.Stopwatch clock = new System.Diagnostics.Stopwatch();
    Bitmap paper, letters;
    int active=-1; bool busy,dirty;
    Stream Resource(string name){return Assembly.GetExecutingAssembly().GetManifestResourceStream(name);}
    static double Number(string s){double x;return double.TryParse(s,NumberStyles.AllowDecimalPoint|NumberStyles.AllowLeadingSign,inv,out x)?x:double.NaN;}
    static double Seconds(string t){string[] p=t.Trim().Split(':'); if(p.Length!=2)return -1; double a=Number(p[0]),b=Number(p[1]);return a>=0&&a==Math.Floor(a)&&b>=0&&b<60?a*60+b:-1;}
    static string Stamp(double v){return ((int)(v/60)).ToString("00")+":"+(v%60).ToString("00.00",inv);}
    T Add<T>(T c,int x,int y,int w,int h) where T:Control {c.SetBounds(x,y,w,h);Controls.Add(c);return c;}
    Label Caption(string s,int x,int y,int w,int h, float size,Color color) {
        return Add(new Label{Text=s,Font=new Font("Segoe UI",size,FontStyle.Regular,GraphicsUnit.Pixel),ForeColor=color,TextAlign=ContentAlignment.MiddleLeft},x,y,w,h);
    }
    Button ButtonFor(string s,int x,int y,int w,Action onClick,bool primary=false) {
        var b=Add(new Button {Text=s,FlatStyle=FlatStyle.Flat,BackColor=primary?gold:field,ForeColor=primary?BackColor:ink,Cursor=Cursors.Hand},x,y,w,36);
        b.FlatAppearance.BorderSize=0;b.Click+=(o,e)=>onClick();return b;
    }
    public ShrineEditor(string scratch=null) {
        AutoScaleMode=AutoScaleMode.None; ClientSize=new Size(1000,686);StartPosition=FormStartPosition.CenterScreen;
        FormBorderStyle=FormBorderStyle.FixedSingle;MaximizeBox=false;Text="Dark Shrine   /   Dialogue";
        BackColor=Color.FromArgb(23,21,31);ForeColor=ink;Font=new Font("Segoe UI",15,FontStyle.Regular,GraphicsUnit.Pixel);
        paper=new Bitmap(Resource("Paper"));letters=new Bitmap(Resource("Letters"));
        using(var sr=new StreamReader(Resource("Widths")))while(!sr.EndOfStream){var v=sr.ReadLine().Split(' ');char c=(char)int.Parse(v[0]);index[c]=index.Count;widths[c]=Number(v[1]);}
        string[] paths=scratch!=null?new[]{scratch}:File.Exists(local)?new[]{local}:new[]{project,build};
        foreach(string file in paths.Where(File.Exists))versions.Add(file,File.ReadAllText(file));
        if(versions.Count==0)throw new Exception("Keep the editor beside DarkCloudRebirth.exe.");
        if(versions.Values.Select(x=>x.Replace("\r","")).Distinct().Count()>1)throw new Exception("The project and playtest scripts differ. Open the editor in the playtest folder to edit that copy separately.");
        foreach(string row in versions.Values.First().Split('\n'))if(row.Trim().Length>0&&!row.Trim().StartsWith("#")){
            var f=row.Split('|').Select(a=>a.Trim()).ToArray();if(f.Length!=8)throw new Exception("Check the script row "+row);
            cues.Add(f);
        }
        Caption("Dark Shrine",24,12,236,48,30,ink);
        Caption("DIALOGUE    /    04:52",27,59,230,24,13,gold);
        Caption("Speech bubble",292,17,270,38,23,ink);
        Caption("Automatic playback  ·  No button prompt",292,55,530,26,15,gold);
        Add(list,24,98,238,489);list.BackColor=field;list.ForeColor=ink;list.BorderStyle=BorderStyle.None;list.IntegralHeight=false;
        list.Font=new Font("Consolas",15,FontStyle.Regular,GraphicsUnit.Pixel);list.ItemHeight=27;list.DrawMode=DrawMode.OwnerDrawFixed;
        list.DrawItem+=(o,e)=>{if(e.Index<0)return;bool sel=(e.State&DrawItemState.Selected)!=0;using(var brush=new SolidBrush(sel?gold:field))e.Graphics.FillRectangle(brush,e.Bounds);TextRenderer.DrawText(e.Graphics,(string)list.Items[e.Index],list.Font,new Point(5,e.Bounds.Top+4),sel?BackColor:ink);};
        list.SelectedIndexChanged+=(o,e)=>{if(!busy)SelectCue(list.SelectedIndex);};
        ButtonFor("Add line",24,601,112,()=>Insert());
        ButtonFor("Remove",144,601,118,()=>{if(cues.Count<=1||active<0)return;if(MessageBox.Show("Remove this line? You can still close without saving.","Dark Shrine",MessageBoxButtons.YesNo)==DialogResult.Yes){cues.RemoveAt(active);dirty=true;Reload(Math.Min(active,cues.Count-1));}});
        int[] pos={292,437,582,292,440,588,736,292};
        int[] wid={130,130,390,130,130,130,236,680};
        string[] titles={"Start","End","Speaker","Centre X","Centre Y","Pointer X","Letters per second","Dialogue"};
        for(int i=0;i<8;i++){
            int n=i,y=i<3?98:i==7?175:313;
            Caption(titles[i],pos[i],y,wid[i],23,14,gold);
            var box=Add(new TextBox{Multiline=true,BorderStyle=BorderStyle.FixedSingle,BackColor=field,ForeColor=ink,Font=new Font("Segoe UI",i==7?19:16,FontStyle.Regular,GraphicsUnit.Pixel)},pos[i],y+26,wid[i],i==7?102:34);
            box.ScrollBars=i==7?ScrollBars.Vertical:ScrollBars.None;box.AcceptsReturn=i==7;box.WordWrap=i==7;
            box.TextChanged+=(o,e)=>{if(busy||active<0)return;dirty=true;anim.Stop();clock.Reset();cues[active][n]=box.Text.Replace("\r","").Replace("\n",n==7?"\\n":" ").Trim();busy=true;list.Items[active]=Row(active);busy=false;RefreshPreview();};
            edit[i]=box;
        }
        Caption("Use 0 to 1 for position. Set the pointer to -1 to hide it.",292,376,674,24,14,ink);
        Add(panel,292,411,680,156);panel.BackColor=Color.FromArgb(40,33,42);panel.Paint+=(o,e)=>PaintCue(e.Graphics);
        Add(counter,292,567,670,27);counter.ForeColor=gold;
        ButtonFor("Preview",292,601,116,()=>{clock.Restart();anim.Start();});
        ButtonFor("Save changes",798,601,174,()=>{try{SaveCues();}catch(Exception ex){status.Text=ex.Message;}},true);
        Add(status,24,648,958,32);status.ForeColor=ink;
        status.Text=versions.Count==2?"Saving updates the project and playtest. Restart the scene to see your changes.":"Saving updates this copy. Restart the scene to see your changes.";
        anim.Tick+=(o,e)=>{if(active<0)return;var q=cues[active];if(clock.Elapsed.TotalSeconds>Seconds(q[1])-Seconds(q[0])+.35){anim.Stop();clock.Reset();}panel.Invalidate();};
        FormClosing+=(o,e)=>{if(dirty&&MessageBox.Show("Discard unsaved changes?","Dark Shrine",MessageBoxButtons.YesNo)!=DialogResult.Yes)e.Cancel=true;};
        Reload(0);
    }
    string Row(int n){return cues[n][0].PadRight(10)+cues[n][2];}
    void Reload(int n){busy=true;list.Items.Clear();for(int j=0;j<cues.Count;j++)list.Items.Add(Row(j));list.SelectedIndex=n;busy=false;SelectCue(n);}
    void SelectCue(int i){if(i<0)return;active=i;busy=true;for(int n=0;n<8;n++)edit[n].Text=cues[i][n].Replace("\\n",Environment.NewLine);busy=false;clock.Reset();anim.Stop();RefreshPreview();}
    void Insert(){
        double start=0,end=0;int i;
        for(int t=0;t<=cues.Count;t++){
            i=(active+1+t)%(cues.Count+1);
            start=i==0?0:Seconds(cues[i-1][1]);end=i==cues.Count?292:Seconds(cues[i][0]);
            if(end-start<.8)continue;
            cues.Insert(i,new[]{Stamp(start),Stamp(Math.Min(start+3,end)),"Speaker","0.5","0.8","-1","70",""});dirty=true;Reload(i);edit[7].Focus();return;
        }
        status.Text="Make a gap of at least 0.8 seconds by adjusting a line first.";
    }
    double WidthOf(string s,double size){return s.Sum(c=>widths.ContainsKey(c)?widths[c]:widths['?'])*size/100;}
    List<string> LayoutText(string s,out double size){
        var rows=new List<string>();for(size=48;size>=30;size-=2){
            rows.Clear();
            foreach(string para in s.Replace("\\n","\n").Split('\n')){
                string row="";
                foreach(string word in para.Split(new[]{' ','\t'},StringSplitOptions.RemoveEmptyEntries)){
                    string next=row==""?word:row+" "+word;
                    if(row!=""&&WidthOf(next,size)>1070){rows.Add(row);row=word;}else row=next;
                }
                if(row.Length>0)rows.Add(row);
            }
            double em=size;
            if(rows.Count<=4&&rows.All(x=>WidthOf(x,em)<=1070))break;
        }
        return rows;
    }
    void RefreshPreview(){
        string[] q=cues[active];double d=Seconds(q[1])-Seconds(q[0]);double words=q[7].Replace("\\n"," ").Split(new[]{' '},StringSplitOptions.RemoveEmptyEntries).Length;
        counter.Text=d.ToString("0.00",inv)+" seconds   ·   "+words+" words"+(words>d*4.5?"   ·   Fast read":"");
        panel.Invalidate();
    }
    void PaintCue(Graphics g){
        if(active<0)return;
        var q=cues[active];double size;var rows=LayoutText(q[7],out size);
        if(rows.Count==0||size<30||!ValidPosition(q))return;
        double age=clock.IsRunning?clock.Elapsed.TotalSeconds:100, duration=Seconds(q[1])-Seconds(q[0]);
        if(clock.IsRunning&&age>=duration)return;
        double width=rows.Max(s=>WidthOf(s,size)),w=Math.Max(396,width+188),h=116+(rows.Count-1)*size*1.08;
        double cx=Math.Min(1548-w/2,Math.Max(52+w/2,Number(q[3])*1600)),tail=Math.Min(w/2-157,Math.Max(157-w/2,Number(q[5])*1600-cx));
        double[] x={-w/2,104-w/2,tail-52,tail+52,w/2-104,w/2},y={-h/2-60,-h/2+25,-19,19,h/2-25,h/2+32};
        int[] u={0,104,460,564,920,1024},v={0,85,99,137,151,208};
        double z=Math.Min(660/w,150/(h+92));
        Func<double,int> X=a=>(int)Math.Round(340+a*z),Y=b=>(int)Math.Round(78+(b+14)*z);
        g.InterpolationMode=InterpolationMode.HighQualityBicubic;g.PixelOffsetMode=PixelOffsetMode.HighQuality;
        for(int a=0;a<5;a++)for(int b=0;b<5;b++){
            var rect=Rectangle.FromLTRB(X(x[a]),Y(y[b]),X(x[a+1]),Y(y[b+1]));
            if(rect.Width>0&&rect.Height>0)g.DrawImage(paper,rect,3*(a==2&&Number(q[5])<0?200:u[a]),3*v[b],3*(u[a+1]-u[a]),3*(v[b+1]-v[b]),GraphicsUnit.Pixel);
        }
        int count=rows.Sum(s=>s.Length); double rate=Number(q[6]);
        int visible=rate<=0||!clock.IsRunning?count:(int)Math.Floor((age-.104)*Math.Max(rate,count/Math.Max(.1,duration-.44)));
        double baseline=size*(.295-(rows.Count-1)*.54),em=size/100;
        using(var attr=new ImageAttributes()){
            var m=new ColorMatrix();m.Matrix00=.20f;m.Matrix11=.11f;m.Matrix22=.055f;attr.SetColorMatrix(m);
            foreach(string s in rows){
                double pen=-width/2;
                foreach(char ch in s){
                    if(--visible<0)return;
                    char c=index.ContainsKey(ch)?ch:'?';int k=index[c];
                    if(c!=' ')g.DrawImage(letters,new Rectangle(X(pen-16*em),Y(baseline-108*em),(int)Math.Round(128*em*z),(int)Math.Round(160*em*z)),128*(k%16),160*(k/16),128,160,GraphicsUnit.Pixel,attr);
                    pen+=widths[c]*em;
                }
                baseline+=size*1.08;
            }
        }
    }
    bool ValidPosition(string[] q){
        return Number(q[3])>=0&&Number(q[3])<=1&&Number(q[4])>=0&&Number(q[4])<=1&&(Number(q[5])==-1||Number(q[5])>=0&&Number(q[5])<=1)&&Number(q[6])>=0&&Number(q[6])<=999;
    }
    void SaveCues(){
        var rows=new List<string>();
        foreach(string comment in versions.Values.First().Split('\n'))if(comment.StartsWith("#"))rows.Add(comment.TrimEnd());
        double end=0;
        for(int i=0;i<cues.Count;i++){
            string[] q=cues[i];double a=Seconds(q[0]),b=Seconds(q[1]),size;
            string issue=null;
            if(a<0||b<0||b-a<.4||b>292)issue="Use mm:ss.xx within 04:52 and allow at least 0.4 seconds.";
            else if(a<end)issue="Two time slots overlap. Change the start or end time.";
            else if(!ValidPosition(q))issue="Check position or speed. Use a decimal point.";
            else if(q[2]==""||q[7]==""||q.Any(x=>x.Contains("|")))issue="Enter a speaker and text without a pipe symbol.";
            else if(q[7].Any(c=>!index.ContainsKey(c)))issue="Unsupported character: "+q[7].First(c=>!index.ContainsKey(c));
            else if(LayoutText(q[7],out size).Count==0||size<30)issue="Split this line into shorter pages.";
            if(issue!=null){Reload(i);throw new Exception("Line "+(i+1)+"   "+issue);}
            end=b;rows.Add(string.Join(" | ",q));
        }
        string data=string.Join("\r\n",rows)+"\r\n";
        foreach(string f in versions.Keys)if(File.ReadAllText(f)!=versions[f])throw new Exception("The script was changed outside the editor. Reopen it before saving.");
        var files=versions.Keys.ToArray();
        string tag=DateTime.Now.ToString("yyyyMMdd-HHmmss-fff");
        foreach(string f in files)File.WriteAllText(f+".new",data,new UTF8Encoding(false));
        foreach(string f in files){
            string backup=Path.Combine(Path.GetDirectoryName(f),"Backups");
            Directory.CreateDirectory(backup);
            File.Replace(f+".new",f,Path.Combine(backup,"DarkShrine-"+tag+".txt"));
            versions[f]=data;
        }
        dirty=false;status.Text="Saved. Restart the Dark Shrine scene to see the changes. Previous text is in Backups.";
    }
    [STAThread] static int Main(string[] args){
        Application.EnableVisualStyles(); Application.SetCompatibleTextRenderingDefault(false);
        try{
            if(args.Length==1&&args[0]=="--self-test"){
                string scratch=Path.Combine(root,"DialogueTest.txt");
                using(var form=new ShrineEditor(scratch)){
                    for(int i=0;i<form.cues.Count;i++){form.SelectCue(i);using(var b=new Bitmap(680,156))using(var g=Graphics.FromImage(b))form.PaintCue(g);}
                    form.Reload(0);
                    form.ShowInTaskbar=false;
                    form.Opacity=0;
                    form.Show();
                    form.Update();
                    using(var b=new Bitmap(form.Width,form.Height)){
                        form.DrawToBitmap(b,new Rectangle(0,0,b.Width,b.Height));
                        b.Save(Path.Combine(root,"EditorCheck.png"));
                    }
                    form.Hide();
                    form.edit[7].Text="Preview test.";
                    form.SaveCues();
                    if(!File.ReadAllText(scratch).Contains("Preview test."))return 2;
                    form.Insert();form.edit[7].Text="Added line.";form.SaveCues();
                    if(!File.ReadAllText(scratch).Contains("Added line."))return 3;
                }
                return 0;
            }
            Application.Run(new ShrineEditor());return 0;
        }catch(Exception ex){
            if(args.Length>0){File.WriteAllText(Path.Combine(root,"TestFailure.txt"),ex.ToString());return 1;}
            MessageBox.Show(ex.Message,"Dark Shrine");return 1;
        }
    }
}

