function [mode, bal, u_sw] = rwp_supervisor(phi, phid, w, u_prev, par)
%#codegen
% 스윙업 + 모드 전환. 보드의 App/control.c 와 같은 로직이다.
%   입력: phi (직립 기준 각도, -pi~pi), phid (각속도), w (휠 속도), u_prev (직전 전압)
%   출력: mode (1 스윙업, 2 균형, 3 고장), bal (균형이면 1), u_sw (스윙업 전압)
% Simulink 에서는 MATLAB Function 블록 안에 들어가며, 샘플링 주기마다 한 번 실행된다.
Ts = par(1);        w0 = par(2);        gain = par(3);      vmax = par(4);
Et0 = par(5);       Estep = par(6);     Emax = par(7);      kickV = par(8);
kickT = par(9);     catchA = par(10);   catchE = par(11);   fallA = par(12);
wlim = par(13);     satT = par(14);     overT = par(15);    okT = par(16);
maxRetry = par(17); stillA = par(18);   rekickT = par(19);  lostT = par(20);
mustT = par(21);    satV = par(22);

persistent m kick sat over balt still stillphi retries must fallt Et judged phiold
if isempty(m)
    kick = 0; sat = 0; over = 0; balt = 0; still = 0; stillphi = phi;
    retries = 0; must = 0; fallt = 0; Et = Et0; judged = 0; phiold = phi;
    if abs(phi) < catchA
        m = 2;
    else
        m = 1; kick = kickT;
    end
end

% 직전 주기의 전압으로 포화 시간을 센다
if m == 2 && abs(u_prev) >= satV
    sat = sat + Ts;
else
    sat = 0;
end

% 진자가 멈춰 있는 시간
dphi = phi - stillphi;
if dphi > pi, dphi = dphi - 2*pi; elseif dphi < -pi, dphi = dphi + 2*pi; end
if abs(dphi) > stillA
    stillphi = phi; still = 0;
else
    still = still + Ts;
end

E = 0.5*(phid/w0)^2 + cos(phi) - 1;     % 정규화 에너지. 0 = 꼭대기에서 정지
fast = abs(w) > wlim;

% ---------- 모드 전환 ----------
if m == 1
    if abs(phi) > fallA, must = 0; end
    if must > 0, fallt = fallt + Ts; end
    if must > 0 && fallt > mustT
        m = 3;                                          % 포기했는데 안 떨어짐 = 각도 기준이 틀어짐
    elseif must == 0 && ~fast && abs(phi) < catchA && abs(E) < catchE
        m = 2; sat = 0; balt = 0;                       % 잡기
    else
        if E < -1.9
            if still > rekickT, kick = kickT; still = 0; over = 0; end   % 아래에 멈춤 → 다시 밀기
        elseif still > lostT
            m = 3;                                      % 아래가 아닌데 멈춰 있음
        end
        if fast, over = over + Ts; else, over = 0; end
        if over > overT, m = 3; end
    end
elseif m == 2
    fell = abs(phi) > fallA;
    if fell || fast || sat > satT
        retries = retries + 1;
        if retries > maxRetry
            m = 3;
        else
            m = 1; kick = 0; over = 0; still = 0; fallt = 0;             % 다시 스윙업
            if fell, must = 0; else, must = 1; end
        end
    else
        balt = balt + Ts;
        if balt > okT, retries = 0; end
    end
end

% ---------- 스윙업 목표 에너지 자동 보정 (한 번 흔들 때마다) ----------
if m == 1
    if abs(phi) > pi/2
        judged = 0;
    elseif judged == 0
        if (phi > 0) ~= (phiold > 0)                    % 꼭대기를 지나감
            if E > catchE && E < Et + 0.1, Et = Et - Estep; end
            judged = 1;
        elseif phi*phid > 0                             % 못 넘고 되돌아옴
            if abs(phi) < 40*pi/180, Et = Et + Estep; end
            judged = 1;
        end
        Et = min(max(Et, 0), Emax);
    end
end
phiold = phi;

% ---------- 출력 ----------
u_sw = 0;
if m == 1
    if kick > 0
        kick = kick - Ts;
        u_sw = kickV;
    else
        u_sw = min(max(gain*(E - Et)*phid, -vmax), vmax);
    end
end
mode = m;
if m == 2, bal = 1; else, bal = 0; end
end
