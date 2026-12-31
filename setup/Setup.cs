// Only the Windows setup front end uses the system .NET Framework.
using System;
using System.IO;
using System.Linq;
using System.Reflection;
using System.Threading;
using System.Diagnostics;
using System.Windows;
using System.Windows.Input;
using System.Windows.Controls;
using System.Windows.Media;
using System.Windows.Media.Imaging;
using System.Windows.Markup;
using System.Windows.Threading;
using System.ComponentModel;
using Microsoft.Win32;
using System.Windows.Media.Animation;

class Setup {
#if REMOVE
    const bool remove = true;
#else
    const bool remove = false;
#endif
    static string target = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),"Programs","LitterPlayer");
    static string player = Path.Combine(target,"LitterPlayer.exe");
    static Window window;
    static Button primary, cancel, close;
    static CheckBox desktop;
    static TextBlock heading, path;
    static Border track, bar;
    static bool busy, done, upgrade;
    static int code=1;
    static Stream Asset(string name) {
        return Assembly.GetExecutingAssembly().GetManifestResourceStream(name);
    }
    static BitmapImage Image(string name) {
        var bitmap=new BitmapImage();
        using(var stream=Asset(name)){
            bitmap.BeginInit();
            bitmap.StreamSource=stream;
            bitmap.CacheOption=BitmapCacheOption.OnLoad;
            bitmap.EndInit();
        }
        return bitmap;
    }
    static T Find<T>(string name) where T:FrameworkElement {
        return (T)window.FindName(name);
    }
    static bool Playing() {
        return PlayerExit.Running(player);
    }
    static int Install(bool shortcut, System.Action onUpdating=null) {
        if(Directory.Exists(target) && !File.Exists(Path.Combine(target,"Uninstall.exe"))
           && Directory.EnumerateFileSystemEntries(target).Any())return 4;
        string folder=Path.Combine(Path.GetTempPath(),"LitterPlayer-"+Guid.NewGuid().ToString("N"));
        Directory.CreateDirectory(folder);
        string engine=Path.Combine(folder,"install.exe");
        try {
            using(var file=File.Create(engine))using(var input=Asset("payload"))input.CopyTo(file);
            // Prepare the payload before asking any running instance to save and close.
            if(!PlayerExit.CloseAndWait(player,12000)) return 3;
            if(onUpdating!=null)onUpdating();
            var pi=new ProcessStartInfo(engine,shortcut?"/S /desktop":"/S"){UseShellExecute=false,CreateNoWindow=true};
            using(var p=Process.Start(pi)){p.WaitForExit();return p.ExitCode;}
        } finally {
            if(File.Exists(engine))File.Delete(engine);
            if(!Directory.EnumerateFileSystemEntries(folder).Any())Directory.Delete(folder);
        }
    }
    static void Action(object sender, RoutedEventArgs args) {
        if(busy)return;
        if(done){Process.Start(player);window.Close();return;}
        if(remove){
            if(Playing()){heading.Text="卸载前请退出 LitterPlayer";return;}
            code=0;window.Close();return;
        }
        bool closing=upgrade && Playing();
        bool link=desktop.IsChecked==true;
        busy=true;primary.IsEnabled=cancel.IsEnabled=close.IsEnabled=false;
        desktop.Visibility=Visibility.Collapsed;
        track.Visibility=Visibility.Visible;
        heading.Text=closing?"正在保存播放进度并退出":upgrade?"正在更新":"正在安装";
        path.Text=target;
        primary.Content="请稍候";
        var timer=new DispatcherTimer { Interval=TimeSpan.FromMilliseconds(120) };
        var watch=DateTime.UtcNow.AddSeconds(-1);
        timer.Tick+=(s,e)=>{
            try {
                long bytes=Directory.Exists(target)?new DirectoryInfo(target).EnumerateFiles("*",SearchOption.AllDirectories)
                    .Where(f=>!upgrade||f.CreationTimeUtc>=watch).Sum(f=>f.Length):0;
                double value=Math.Min(.98, .04+(double)bytes/Build.Size*.94);
                bar.Width=track.ActualWidth*value;
            } catch(IOException) {}
        };
        timer.Start();
        var worker=new BackgroundWorker();
        worker.DoWork+=(s,e)=>e.Result=Install(link,delegate {
            if(closing)window.Dispatcher.Invoke(new System.Action(delegate {heading.Text="正在更新";}));
        });
        worker.RunWorkerCompleted+=(s,e)=>{
            timer.Stop();busy=false;
            primary.IsEnabled=cancel.IsEnabled=close.IsEnabled=true;
            if(e.Error!=null|| (int)e.Result!=0){
                heading.Text=upgrade?"更新未完成":"安装未完成";
                path.Text=e.Error!=null?"请检查可用空间和文件夹权限":(int)e.Result==3?"播放器仍在响应退出请求，请关闭对话框后重试":(int)e.Result==4?"目标目录已有其他文件，请先检查":"请关闭占用中的程序后重试";
                primary.Content="重试";track.Visibility=Visibility.Collapsed;return;
            }
            Completed();
        };
        worker.RunWorkerAsync();
    }
    static void Completed() {
        code=0;done=true;
        desktop.Visibility=Visibility.Collapsed;
        track.Visibility=Visibility.Visible;
        track.UpdateLayout();
        bar.Width=track.ActualWidth;
        heading.Text=upgrade?"更新完成":"安装完成";
        primary.Content="打开 LitterPlayer";cancel.Content="完成";
    }
#if PREVIEW
    static void Snapshot(string name) {
        window.UpdateLayout();
        if(Math.Abs(primary.ActualWidth-cancel.ActualWidth)>.01 || cancel.ActualWidth<200)
            throw new InvalidOperationException("Unbalanced action widths");
        File.AppendAllText("build/setup-layout.txt",name+" "+cancel.ActualWidth+" "+primary.ActualWidth+Environment.NewLine);
        var bitmap=new RenderTargetBitmap(1040,792,192,192,PixelFormats.Pbgra32);
        bitmap.Render(window);
        var encoder=new PngBitmapEncoder();
        encoder.Frames.Add(BitmapFrame.Create(bitmap));
        using(var stream=File.Create("build/setup-"+name+".png"))encoder.Save(stream);
    }
#endif
    [STAThread] static int Main(string[] args) {
        upgrade=File.Exists(player);
#if PREVIEW
        upgrade=args.Contains("/update");
#else
        if(!remove && args.Contains("/S")) return Install(false);
#endif
        using(var stream=Asset("layout"))window=(Window)XamlReader.Load(stream);
        window.Icon=Image("logo");
        Find<Image>("Logo").Source=window.Icon;
        Find<Border>("Scene").Background=new ImageBrush(Image("sea")){Stretch=Stretch.UniformToFill};
        Find<TextBlock>("Version").Text=Build.Display;
        primary=Find<Button>("Action");cancel=Find<Button>("Cancel");close=Find<Button>("Exit");
        heading=Find<TextBlock>("Heading");path=Find<TextBlock>("Path");
        track=Find<Border>("Track");bar=Find<Border>("Bar");
        desktop=Find<CheckBox>("Desktop");
        desktop.IsChecked=!upgrade||File.Exists(Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.DesktopDirectory),"LitterPlayer.lnk"));
        heading.Text=remove?"卸载 LitterPlayer？":upgrade?"更新 LitterPlayer":"安装 LitterPlayer";
        path.Text=remove?"移除程序和快捷方式，保留播放记录和个人设置。":target;
        primary.Content=remove?"卸载":upgrade?(Playing()?"退出并更新":"立即更新"):"立即安装";
        if(remove||upgrade)desktop.Visibility=Visibility.Collapsed;
        close.Click+=delegate{window.Close();};cancel.Click+=delegate{window.Close();};
        primary.Click+=Action;
        window.MouseLeftButtonDown+=(s,e)=>{if(e.ButtonState==MouseButtonState.Pressed)window.DragMove();};
        window.Closing+=(s,e)=>e.Cancel=busy;
        window.KeyDown+=(s,e)=>{if(e.Key==Key.Escape && !busy)window.Close();};
        if(SystemParameters.ClientAreaAnimation)
            window.BeginAnimation(UIElement.OpacityProperty,new DoubleAnimation(0,1,TimeSpan.FromMilliseconds(150)));
#if PREVIEW
        window.ContentRendered+=delegate{
            window.BeginAnimation(UIElement.OpacityProperty,null);
            window.Opacity=1;
            Snapshot(upgrade?"update":"preview");
            Completed();
            Snapshot(upgrade?"updated":"complete");
            window.Close();
        };
#endif
        window.ShowDialog();
        return code;
    }
}
