function rwp_real_compare(logfile)
% 시뮬레이션을 실행하고 그래프(PNG)를 results 폴더에 저장한다.
%   rwp_real_compare                  : 시뮬레이션끼리만 비교
%   rwp_real_compare('../pid5_clean.csv') : 보드 로그(monitor.py --log 로 저장)도 같이 비교
if nargin < 1, logfile = ''; end
here = fileparts(mfilename('fullpath'));
outdir = fullfile(here, 'results');
if ~exist(outdir, 'dir'), mkdir(outdir); end

% ---------- 0. 풀어 그린 PID = 내장 PID 블록 ? ----------
d = rwp_real_check();
fprintf('0. 내장 PID 블록과의 최대 차이: %.2g V  (1e-6 보다 작으면 같은 식)\n', d);

% ---------- 1. 아날로그 vs 디지털 ----------
P  = rwp_real_params();
ra = rwp_real_run('rwp_real_analog',  P);
rd = rwp_real_run('rwp_real_digital', P);
fprintf('\n1. 스윙업 + 균형 (1 ms)\n');
report('아날로그', ra);
report('디지털',   rd);
plot_runs({ra, rd}, {'아날로그', '디지털 1 ms'}, '스윙업 + 균형: 아날로그 vs 디지털', fullfile(outdir, '1_swingup_analog_vs_digital.png'));

% 스윙업은 작은 차이에도 잡는 시각이 달라지므로, PID 만 비교하려면 같은 각도에서 시작한다
P.phi0 = -0.05; P.Tstop = 2;
ra = rwp_real_run('rwp_real_analog',  P);
rd = rwp_real_run('rwp_real_digital', P);
fprintf('\n1-2. 균형만 (phi = -0.05 rad 에서 시작, 1 ms)\n');
report('아날로그', ra);
report('디지털',   rd);
fprintf('   각도 차이 최대 %.3f 도\n', max(abs(interp1(rd.t, rd.phi, ra.t, 'linear', 'extrap') - ra.phi))*180/pi);
plot_runs({ra, rd}, {'아날로그', '디지털 1 ms'}, '균형: 아날로그 vs 디지털', fullfile(outdir, '1b_balance_analog_vs_digital.png'));

% ---------- 2. 샘플링 주기 ----------
fprintf('\n2. 샘플링 주기 (phi = -0.05 rad 에서 시작, 균형만)\n');
Ts = [0.001 0.010 0.020 0.025];     % 미분 필터 극점 z = 1 - N*Ts = 0.9, 0, -1, -1.5
runs = cell(1, numel(Ts)); names = runs;
for k = 1:numel(Ts)
    P = rwp_real_params(Ts(k));
    P.phi0 = -0.05; P.Tstop = 2;
    runs{k}  = rwp_real_run('rwp_real_digital', P);
    names{k} = sprintf('%g ms', Ts(k)*1000);
    report(names{k}, runs{k});
end
plot_runs(runs, names, '샘플링 주기 비교', fullfile(outdir, '2_sampling_time.png'));

% ---------- 3. 시뮬레이션 vs 실제 보드 ----------
if ~isempty(logfile)
    rb = read_log(logfile);
    P = rwp_real_params(); P.Tstop = min(120, max(20, rb.t(end)));   % 로그 길이만큼
    rs = rwp_real_run('rwp_real_digital', P);
    fprintf('\n3. 시뮬레이션 vs 실제 보드\n');
    report('시뮬레이션', rs);
    report('실제 보드', rb);
    plot_runs({rs, rb}, {'시뮬레이션', '실제 보드'}, '시뮬레이션 vs 실제 보드', fullfile(outdir, '3_sim_vs_board.png'));
    plot_runs({rs, rb}, {'시뮬레이션', '실제 보드'}, '시뮬레이션 vs 실제 보드 (처음 10초)', fullfile(outdir, '3b_sim_vs_board_10s.png'), 10);
else
    fprintf('\n3. 보드 로그가 없어 건너뜀. 예: rwp_real_compare(''../pid5_clean.csv'')\n');
end

% ---------- 4. 발표자료 PID vs 휠 속도 피드백 + 적분 제한 ----------
% 실제 장치처럼 각도 기준이 0.2 도 틀어졌을 때
P = rwp_real_params(); P.phi0 = -0.05; P.ref_err = 0.2*pi/180; P.Tstop = 10;
new = rwp_real_run('rwp_real_digital', P);
P.Kw = 0; P.Ilim = 24;
old = rwp_real_run('rwp_real_digital', P);
fprintf('\n4. 개선 전 / 후 (phi = -0.05 rad 에서 시작, 각도 기준 오차 0.2 도)\n');
report('발표자료 PID', old);
report('개선 후', new);
plot_runs({old, new}, {'발표자료 PID', '휠 속도 피드백 + 적분 제한'}, '개선 전 vs 후', fullfile(outdir, '4_before_after.png'));
fprintf('\n그래프 저장 폴더: %s\n', outdir);
end

% ======================================================================
function d = rwp_real_check()
load_system(fullfile(fileparts(mfilename('fullpath')), 'rwp_real_pidcheck.slx'));
out = sim('rwp_real_pidcheck');
d = max(abs(out.d_log.Data(:)));
end

function report(name, r)
k = find(r.mode == 2, 1);
if isempty(k)
    fprintf('   %-14s 균형에 들어가지 못함\n', name);
    return
end
lost = sum(diff(r.mode(k:end)) ~= 0 & r.mode(k:end-1) == 2);
fprintf('   %-14s 균형 시작 %5.2f s, 놓침 %d회, 균형 중 최대 휠 %3.0f rad/s, 마지막 각도 %6.2f 도\n', ...
    name, r.t(k), lost, max(abs(r.w(r.mode == 2))), wrap(r.phi(end))*180/pi);
end

function r = read_log(f)
% monitor.py --log 로 저장한 CSV: t_ms,mode,pend,wheel,theta_mrad,theta_dot_mrad_s,wheel_rad_s,u_mV
% 시작(모드가 0 에서 바뀜)한 뒤 가장 길게 동작한 구간을 쓴다.
txt = fileread(f);
lines = strsplit(txt, {'\r', '\n'});
M = zeros(numel(lines), 8); n = 0;
for k = 1:numel(lines)
    v = sscanf(lines{k}, '%f,');
    if numel(v) == 8, n = n + 1; M(n,:) = v.'; end
end
M = M(1:n, :);
on = [0; M(:,2) > 0; 0];
a = find(diff(on) == 1); b = find(diff(on) == -1) - 1;
if isempty(a), error('%s 에 동작한 구간이 없습니다.', f); end
[~, k] = max(b - a);
M = M(a(k):b(k), :);
r.t = (M(:,1) - M(1,1))/1000;
r.mode = M(:,2);  r.phi = M(:,5)/1000;  r.phid = M(:,6)/1000;  r.w = M(:,7);  r.u = M(:,8)/1000;
end

function y = wrap(x)
y = mod(x + pi, 2*pi) - pi;
end

function plot_runs(runs, names, ttl, file, tmax)      % tmax 를 주면 0 ~ tmax 초만 그린다
f = figure('Name', ttl, 'Position', [100 100 900 700]);
lab = {'각도 \phi [도]', '휠 속도 [rad/s]', '전압 [V]'};
for p = 1:3
    subplot(3, 1, p); hold on; grid on;
    for k = 1:numel(runs)
        r = runs{k};
        switch p
            case 1
                y = wrap(r.phi)*180/pi;
                y(abs([0; diff(y)]) > 180) = NaN;       % -180 ↔ 180 넘어가는 선 지우기
            case 2
                y = r.w;
            otherwise
                y = r.u;
        end
        plot(r.t, y, 'LineWidth', 1);
    end
    ylabel(lab{p});
    if nargin > 4, xlim([0 tmax]); end
    if p == 1, title(ttl); legend(names, 'Location', 'best'); end
end
xlabel('시간 [s]');
print(f, file, '-dpng', '-r150');
end
