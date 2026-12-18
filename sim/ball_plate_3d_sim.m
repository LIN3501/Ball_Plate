%% ball_plate_3d_sim.m
% 板球（Ball-on-Plate）系统 —— 动力学 3D 仿真
% 闭环: 小球位置 -> 串级PID -> 平板两轴倾角 -> 小球在板面滚动
% 3D 场景: 平板按倾角实时旋转, 小球贴板面滚动, 9 个目标圆标记 (与赛题图一致)
%
% 物理: 实心均质球纯滚动, 有效质量 m_eff = 7m/5,
%       ax = (5g/7)*sin(thetay) - b*vx,  ay = (5g/7)*cos(thetay)*sin(thetax) - b*vy
% 控制: 位置环 P -> 速度环 PI, 倾角限幅 +-12 deg
%
% 交互运行: MATLAB 中直接 F5
% 批处理运行: matlab -batch "SAVE_PREVIEW=true; ball_plate_3d_sim"
%             自动生成 preview.png / preview.gif

close all; clc;
if ~exist('SAVE_PREVIEW','var')
    SAVE_PREVIEW = ~usejava('desktop');   % 无桌面(批处理)时自动存预览
end

%% ======================= 参数区 =======================
g = 9.81;                 % 重力加速度 (m/s^2)
R = 0.01;                 % 小球半径 (m) = 直径 2cm
L = 0.60;                 % 平板边长 (m) = 600mm
half = L/2;
r_tgt = 0.02;             % 目标圆半径 (m) = 直径 4cm
d = 0.25;                 % 目标圆中心间距 (m) = 25cm
h_plate = 0.25;           % 平板中心离地高度 (m), 仅用于显示

% 9 个目标圆坐标 (x,y), 编号与题图一致: 1 2 3 / 4 5 6 / 7 8 9
coords = [ -d   d;   0   d;   d   d;
           -d   0;   0   0;   d   0;
           -d  -d;   0  -d;   d  -d];

K = 5*g/7;                % 双积分增益 = 7.007 (m/s^2)/rad

% 控制器 (串级 PID: 位置 P + 速度 PI)
Kp_pos = 2.0;             % 位置环比例
Kp_vel = 1.2;             % 速度环比例
Ki_vel = 0.3;             % 速度环积分
v_max  = 1.2;             % 期望速度限幅 (m/s)
theta_max = 12*pi/180;    % 平板倾角限幅 +-12 deg
b_damp = 0.15;            % 等效粘性阻尼 (1/s)

% 仿真步长
dt = 0.01;
t_end = 27;               % 总仿真时长 (s)
tvec = 0:dt:t_end;
N = numel(tvec);

gif_every = 30;           % 每 30 帧抓一帧gif -> 约 90 帧

%% ======================= 仿真预计算 =======================
x = -d; y = d;            % 初始球位 = 目标 1 处 (赛题"任意初始位置")
vx = 0; vy = 0;
ix = 0; iy = 0;           % 速度环积分项
x_hist = zeros(1,N); y_hist = zeros(1,N);
tx_hist = zeros(1,N); ty_hist = zeros(1,N);
tgt_hist = zeros(1,N);
fail = false;

for k = 1:N
    tt = tvec(k);

    % ---- 目标调度: 1 -> 中心5 -> 1 -> 9(含扰动恢复) -> 中心5 ----
    if tt < 6
        tgt = 5;
    elseif tt < 11
        tgt = 1;
    elseif tt < 21
        tgt = 9;
    else
        tgt = 5;
    end
    xd = coords(tgt,1); yd = coords(tgt,2);

    % ---- 抗扰动测试: t=16.5s 给小球一个速度冲击 ----
    if k == round(16.5/dt)
        vx = vx - 0.4;    % 朝 -x 方向 (朝板内) 推, 避免出界
    end

    % ---- 串级 PID ----
    ex = xd - x; ey = yd - y;
    vdx = Kp_pos*ex; vdy = Kp_pos*ey;
    vdx = max(min(vdx, v_max), -v_max);
    vdy = max(min(vdy, v_max), -v_max);

    evx = vdx - vx; evy = vdy - vy;
    ix = ix + evx*dt; iy = iy + evy*dt;
    ix = max(min(ix, 0.5), -0.5);   % 积分限幅(抗饱和)
    iy = max(min(iy, 0.5), -0.5);

    % thetax 绕 X 轴控制 y; thetay 绕 Y 轴控制 x
    thx_des = Kp_vel*evy + Ki_vel*iy;
    thy_des = Kp_vel*evx + Ki_vel*ix;
    thx = max(min(thx_des, theta_max), -theta_max);
    thy = max(min(thy_des, theta_max), -theta_max);

    % ---- 动力学 (实心球纯滚动 + 阻尼) ----
    ax = K*sin(thy)        - b_damp*vx;
    ay = K*cos(thy)*sin(thx) - b_damp*vy;

    % 显式 Euler 积分
    vx = vx + ax*dt;  vy = vy + ay*dt;
    x  = x  + vx*dt;  y  = y  + vy*dt;

    x_hist(k)=x; y_hist(k)=y;
    tx_hist(k)=thx; ty_hist(k)=thy; tgt_hist(k)=tgt;

    if abs(x) > half-0.005 || abs(y) > half-0.005
        fail = true;
    end
end

if fail
    fprintf('警告: 仿真中小球出界!\n');
end

%% ======================= 3D 场景构建 =======================
fig = figure('Color','w','Position',[80 80 1400 720], 'Visible','on');
ax3d = subplot(1,2,1,'Parent',fig);
hold(ax3d,'on'); grid(ax3d,'on');

% 基准地面
[gy,gx] = meshgrid(linspace(-0.45,0.45,2));
surf(ax3d, gx, gy, zeros(size(gx)), ...
    'FaceColor',[0.93 0.93 0.93],'EdgeColor','none');

% 平板 (挂在 hgtransform 下, 随倾角旋转)
plate_tf = hgtransform('Parent', ax3d);
[Xp,Yp] = meshgrid(linspace(-half,half,20));
surf(ax3d, Xp, Yp, zeros(size(Xp)), 'Parent', plate_tf, ...
    'FaceColor',[0.30 0.42 0.60],'EdgeColor',[0.2 0.25 0.35],'FaceAlpha',0.96);

% 9 个目标圆 (板面局部坐标, 随板旋转)
phi = linspace(0,2*pi,60);
h_tgt = gobjects(1,9);
for i=1:9
    h_tgt(i) = line(coords(i,1)+r_tgt*cos(phi), coords(i,2)+r_tgt*sin(phi), ...
        0.0006*ones(size(phi)), 'Parent', plate_tf, ...
        'Color',[0.92 0.85 0.30],'LineWidth',1.5);
end

% 小球 (挂在自己的 hgtransform 下)
ball_tf = hgtransform('Parent', ax3d);
[Xb,Yb,Zb] = sphere(24);
surf(ax3d, Xb*R, Yb*R, Zb*R, 'Parent', ball_tf, ...
    'FaceColor',[0.95 0.45 0.15],'EdgeColor','none','FaceLighting','gouraud');

% 球在板面上的投影阴影
shadow_tf = hgtransform('Parent', ax3d);
[Shx,Shy] = meshgrid(linspace(-R*0.85,R*0.85,2));
surf(ax3d, Shx, Shy, 0.0004*ones(size(Shx)), 'Parent', shadow_tf, ...
    'FaceColor',[0.10 0.10 0.12],'EdgeColor','none','FaceAlpha',0.35);

view(ax3d, -55, 25);
axis(ax3d,'equal');
xlim(ax3d,[-0.45 0.45]); ylim(ax3d,[-0.45 0.45]); zlim(ax3d,[0 0.55]);
xlabel(ax3d,'X (m)'); ylabel(ax3d,'Y (m)'); zlabel(ax3d,'Z (m)');
title(ax3d,'板球系统 —— 动力学 3D 仿真');
camlight(ax3d,'headlight'); lighting(ax3d,'gouraud');

% 2D 顶视轨迹子图
ax2d = subplot(2,2,2,'Parent',fig);
hold(ax2d,'on'); axis(ax2d,'equal');
rectangle(ax2d,'Position',[-half -half L L],'EdgeColor','k');
for i=1:9
    rectangle(ax2d,'Position',[coords(i,1)-r_tgt, coords(i,2)-r_tgt, 2*r_tgt, 2*r_tgt], ...
        'Curvature',[1 1],'EdgeColor',[0.6 0.6 0.6]);
    text(coords(i,1), coords(i,2), num2str(i),'HorizontalAlignment','center', ...
        'FontSize',9,'Color',[0.4 0.4 0.4]);
end
traj = animatedline('Parent',ax2d,'Color',[0.1 0.4 0.9],'LineWidth',1.5);
hball2d = plot(ax2d, x_hist(1), y_hist(1), 'o','MarkerSize',10, ...
    'MarkerFaceColor',[0.95 0.45 0.15],'MarkerEdgeColor','k');
hcur = plot(ax2d, coords(5,1), coords(5,2), 'ro','MarkerSize',14,'LineWidth',2);
xlim(ax2d,[-0.33 0.33]); ylim(ax2d,[-0.33 0.33]);
xlabel(ax2d,'x (m)'); ylabel(ax2d,'y (m)'); title(ax2d,'顶视轨迹 (当前目标=红圈)');

% 误差/倾角子图
axerr = subplot(2,2,4,'Parent',fig);
hold(axerr,'on'); grid(axerr,'on');
hx = plot(axerr, nan, nan, 'r','LineWidth',1.2);
hy = plot(axerr, nan, nan, 'b','LineWidth',1.2);
hth = plot(axerr, nan, nan, 'Color',[0.4 0.7 0.3],'LineWidth',1);
xlim(axerr,[0 t_end]); ylim(axerr,[-0.42 0.42]);
xlabel(axerr,'t (s)'); ylabel(axerr,'误差(m) / 倾角(rad)');
legend(axerr,'e_x','e_y','平均倾角','Location','best');
title(axerr,'位置误差与平板倾角');

% 3D 场景内的状态文字 (时间 / 当前目标)
hinfo = text(ax3d, -0.42, -0.42, 0.42, '', 'FontSize', 11, ...
    'Color',[0.9 0.1 0.1],'FontWeight','bold');

%% ======================= 动画循环 =======================
gifname  = fullfile(pwd,'preview.gif');
pngname  = fullfile(pwd,'preview.png');
pngname2 = fullfile(pwd,'preview_center.png');
png_k  = round(13/dt);     % t≈13s: 球由目标1向目标9运动, 倾角明显
png_k2 = round(25/dt);     % t≈25s: 球已回到中心区稳定停留

for k=1:N
    thx = tx_hist(k); thy = ty_hist(k);
    cx = x_hist(k); cy = y_hist(k);

    % 更新状态文字
    set(hinfo,'String',sprintf('t = %.1f s  |  当前目标: %d', tvec(k), tgt_hist(k)));

    % 平板旋转矩阵 R = Ry(thy) * Rx(-thx)
    cY=cos(thy); sY=sin(thy); cX=cos(thx); sX=sin(thx);
    Rm = [ cY, -sY*sX,  sY*cX;
           0,   cX,     sX;
          -sY, -cY*sX,  cY*cX ];
    M = eye(4); M(1:3,1:3)=Rm; M(1:3,4)=[0;0;h_plate];
    set(plate_tf,'Matrix',M);

    % 球心世界坐标 = R*[x;y;R] + 平板中心
    pw = Rm*[cx;cy;R] + [0;0;h_plate];
    Mb = eye(4); Mb(1:3,4)=pw;
    set(ball_tf,'Matrix',Mb);

    % 阴影位置
    ps = Rm*[cx;cy;0] + [0;0;h_plate] + [0;0;0.0006];
    Ms = eye(4); Ms(1:3,4)=ps;
    set(shadow_tf,'Matrix',Ms);

    % 更新 2D 顶视
    addpoints(traj, cx, cy);
    set(hball2d,'XData',cx,'YData',cy);
    tg = tgt_hist(k);
    set(hcur,'XData',coords(tg,1),'YData',coords(tg,2));
    for i=1:9
        if i==tg
            set(h_tgt(i),'Color',[1 0.1 0.1],'LineWidth',3);
        else
            set(h_tgt(i),'Color',[0.92 0.85 0.30],'LineWidth',1.5);
        end
    end

    % 更新误差曲线
    ex_curve = reshape(coords(tgt_hist(1:k),1),1,[]) - reshape(x_hist(1:k),1,[]);
    ey_curve = reshape(coords(tgt_hist(1:k),2),1,[]) - reshape(y_hist(1:k),1,[]);
    set(hx,'XData',tvec(1:k),'YData',ex_curve);
    set(hy,'XData',tvec(1:k),'YData',ey_curve);
    set(hth,'XData',tvec(1:k),'YData',reshape((tx_hist(1:k)+ty_hist(1:k))/2,1,[]));

    drawnow limitrate;

    if SAVE_PREVIEW
        if k==png_k
            imwrite(frame2im(getframe(fig)), pngname);
            fprintf('saved %s\n',pngname);
        end
        if k==png_k2
            imwrite(frame2im(getframe(fig)), pngname2);
            fprintf('saved %s\n',pngname2);
        end
        if mod(k,gif_every)==0 || k==N
            im = frame2im(getframe(fig));
            im = imresize(im, 0.5);            % GIF 用半分辨率, 减小体积
            [imind,cm] = rgb2ind(im,256);
            if k==gif_every
                imwrite(imind,cm,gifname,'gif','Loopcount',inf,'DelayTime',0.12);
            else
                imwrite(imind,cm,gifname,'gif','WriteMode','append','DelayTime',0.12);
            end
        end
    else
        pause(0.01);
    end
end

if SAVE_PREVIEW
    fprintf('saved %s\n',gifname);
end
fprintf('done. t_end=%.1fs, out_of_bounds=%d\n', t_end, fail);
