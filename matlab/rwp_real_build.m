function rwp_real_build()
% 실제 장치 값으로 된 Simulink 모델을 만든다.
%   rwp_real_analog.slx   : 스윙업 + 아날로그(연속) PID
%   rwp_real_digital.slx  : 스윙업 + 디지털 PID (보드의 control.c 와 같은 차분방정식)
%   rwp_real_pidcheck.slx : 풀어 그린 디지털 PID 와 내장 PID Controller 블록 비교
% 같은 이름의 파일이 있으면 새로 덮어쓴다 (이 스크립트가 만든 파일만).
here = fileparts(mfilename('fullpath'));
load_system('simulink');
build_model('rwp_real_analog',  false, here);
build_model('rwp_real_digital', true,  here);
build_check('rwp_real_pidcheck', here);
fprintf('\n완료. 다음으로 rwp_real_compare 를 실행하세요.\n');
end

% ======================================================================
function start_model(mdl)
if bdIsLoaded(mdl), close_system(mdl, 0); end
new_system(mdl);
P = rwp_real_params();
w = get_param(mdl, 'ModelWorkspace');
assignin(w, 'P', P);
set_param(mdl, 'SolverType','Variable-step', 'Solver','ode15s', ...
    'StopTime','20', 'MaxStep','0.001', 'RelTol','1e-5', 'AbsTol','1e-7', ...
    'ReturnWorkspaceOutputs','on');
end

function finish_model(mdl, here)
f = fullfile(here, [mdl '.slx']);
save_system(mdl, f);
close_system(mdl, 0);
fprintf('만듦: %s\n', f);
end

% ======================================================================
function build_model(mdl, digital, here)
start_model(mdl);
S(mdl, 'Controller', [150 100 300 200]);
S(mdl, 'Plant',      [400 100 550 200]);
build_controller([mdl '/Controller'], digital);
build_plant([mdl '/Plant']);
B(mdl, 'Sinks/To Workspace', 'Log_u',    [400 260 480 290], 'VariableName','u_log',    'SaveFormat','Timeseries', 'SampleTime','0.001');
B(mdl, 'Sinks/To Workspace', 'Log_mode', [400 320 480 350], 'VariableName','mode_log', 'SaveFormat','Timeseries', 'SampleTime','0.001');
B(mdl, 'Sinks/To Workspace', 'Log_x',    [640 130 720 160], 'VariableName','x_log',    'SaveFormat','Timeseries', 'SampleTime','0.001');
B(mdl, 'Sinks/Scope', 'Scope_x', [640 60 680 100]);
W(mdl, 'Controller/1', 'Plant/1');
W(mdl, 'Controller/1', 'Log_u/1');
W(mdl, 'Controller/2', 'Log_mode/1');
W(mdl, 'Plant/1', 'Controller/1');
W(mdl, 'Plant/1', 'Log_x/1');
W(mdl, 'Plant/1', 'Scope_x/1');
finish_model(mdl, here);
end

% ======================================================================
% 플랜트: 발표자료와 같은 식, 같은 상태 순서 x = [phi phi_dot alpha alpha_dot i]
%   J*phi''             = G*sin(phi) - bp*phi' - cp*tanh(phi'/0.02) - T
%   Jr*(phi''+alpha'')  = T,   T = kt*i - br*alpha' - cr*tanh(alpha'/0.5)
%   La*i'               = u - R*i - ke*alpha'
function build_plant(s)
inport(s, 'u', [25 330 55 350]);
outport(s, 'x', [1100 210 1130 230]);
B(s, 'Math Operations/Sum', 'ElecSum', [105 300 135 380], 'Inputs','+--');
gain(s, 'InvL', '1/P.La', [170 315 225 355]);
integ(s, 'Current', '0', [270 315 305 355]);
gain(s, 'kt', 'P.kt', [340 315 390 355]);
gain(s, 'R',  'P.R',  [175 410 225 440]);
gain(s, 'ke', 'P.ke', [175 475 225 505]);
B(s, 'Math Operations/Sum', 'Torque', [425 300 455 370], 'Inputs','+--');
gain(s, 'br', 'P.br', [340 405 390 435]);
friction(s, 'WheelFric', '1/0.5', 'P.cr', [340 520]);
B(s, 'Math Operations/Trigonometric Function', 'sinPhi', [775 25 825 60], 'Operator','sin');
gain(s, 'Gravity', 'P.G', [650 25 710 60]);
B(s, 'Math Operations/Sum', 'PendSum', [530 120 560 220], 'Inputs','+---');
gain(s, 'InvJ', '1/P.J', [595 145 645 185]);
integ(s, 'PhiDot', '0', [685 145 720 185]);
integ(s, 'Phi', 'P.phi0', [775 145 810 185]);
gain(s, 'bp', 'P.bp', [600 240 650 270]);
friction(s, 'PendFric', '1/0.02', 'P.cp', [600 620]);
gain(s, 'InvJr', '1/P.Jr', [505 320 555 355]);
B(s, 'Math Operations/Sum', 'RelAcc', [600 300 630 370], 'Inputs','+-');
integ(s, 'AlphaDot', '0', [685 315 720 355]);
integ(s, 'Alpha', '0', [775 315 810 355]);
B(s, 'Signal Routing/Mux', 'Mux_x', [980 100 985 360], 'Inputs','5');
W(s,'u/1','ElecSum/1');         W(s,'R/1','ElecSum/2');          W(s,'ke/1','ElecSum/3');
W(s,'ElecSum/1','InvL/1');      W(s,'InvL/1','Current/1');
W(s,'Current/1','kt/1');        W(s,'Current/1','R/1');
W(s,'kt/1','Torque/1');         W(s,'br/1','Torque/2');          W(s,'WheelFric/1','Torque/3');
W(s,'Phi/1','sinPhi/1');        W(s,'sinPhi/1','Gravity/1');
W(s,'Gravity/1','PendSum/1');   W(s,'bp/1','PendSum/2');         W(s,'PendFric/1','PendSum/3');  W(s,'Torque/1','PendSum/4');
W(s,'PendSum/1','InvJ/1');      W(s,'InvJ/1','PhiDot/1');        W(s,'PhiDot/1','Phi/1');
W(s,'PhiDot/1','bp/1');         W(s,'PhiDot/1','PendFric_in/1');
W(s,'Torque/1','InvJr/1');      W(s,'InvJr/1','RelAcc/1');       W(s,'InvJ/1','RelAcc/2');
W(s,'RelAcc/1','AlphaDot/1');   W(s,'AlphaDot/1','Alpha/1');
W(s,'AlphaDot/1','br/1');       W(s,'AlphaDot/1','ke/1');        W(s,'AlphaDot/1','WheelFric_in/1');
W(s,'Phi/1','Mux_x/1');         W(s,'PhiDot/1','Mux_x/2');       W(s,'Alpha/1','Mux_x/3');
W(s,'AlphaDot/1','Mux_x/4');    W(s,'Current/1','Mux_x/5');      W(s,'Mux_x/1','x/1');
end

function friction(s, name, inv_width, level, xy)
% 쿨롱 마찰 = level * tanh(속도 * inv_width)
gain(s, [name '_in'], inv_width, [xy(1) xy(2) xy(1)+50 xy(2)+30]);
B(s, 'Math Operations/Trigonometric Function', [name '_tanh'], [xy(1)+80 xy(2) xy(1)+130 xy(2)+30], 'Operator','tanh');
gain(s, name, level, [xy(1)+160 xy(2) xy(1)+210 xy(2)+30]);
W(s, [name '_in/1'], [name '_tanh/1']);
W(s, [name '_tanh/1'], [name '/1']);
end

% ======================================================================
% 제어기 = 측정(Measure) + 모드 전환/스윙업(Supervisor) + 균형 PID(PID) + 전압 제한
function build_controller(s, digital)
inport(s, 'x', [20 205 50 225]);
outport(s, 'u', [1000 205 1030 225]);
outport(s, 'mode', [1000 405 1030 425]);
S(s, 'Measure', [110 170 220 270]);
S(s, 'PID', [520 120 640 220]);
if digital
    build_measure_digital([s '/Measure']);
    build_pid_digital([s '/PID']);
else
    build_measure_analog([s '/Measure']);
    build_pid_analog([s '/PID']);
end
% Supervisor 는 두 모델 모두 샘플링 주기마다 실행한다 → 차이는 균형 PID 뿐
for k = 1:3
    n = sprintf('Hold%d', k);
    B(s, 'Discrete/Zero-Order Hold', n, [290 280+50*k 320 310+50*k], 'SampleTime','P.Ts');
    W(s, sprintf('Measure/%d', k), [n '/1']);
end
B(s, 'Discrete/Unit Delay', 'u_prev', [290 480 320 510], 'InitialCondition','0', 'SampleTime','P.Ts');
B(s, 'Sources/Constant', 'par', [290 530 320 560], 'Value','P.sup');
B(s, 'User-Defined Functions/MATLAB Function', 'Supervisor', [400 330 520 560]);
set_function_code([s '/Supervisor'], 'rwp_supervisor.m');
B(s, 'Signal Routing/Switch', 'ModeSwitch', [740 180 780 250], 'Criteria','u2 >= Threshold', 'Threshold','0.5');
B(s, 'Discontinuities/Saturation', 'Vlimit', [850 195 890 235], 'UpperLimit','P.Vmax', 'LowerLimit','-P.Vmax');
for k = 1:3, W(s, sprintf('Hold%d/1', k), sprintf('Supervisor/%d', k)); end
W(s, 'u_prev/1', 'Supervisor/4');
W(s, 'par/1', 'Supervisor/5');
W(s, 'x/1', 'Measure/1');
W(s, 'Measure/1', 'PID/1');             % phi
W(s, 'Measure/3', 'PID/2');             % 휠 속도
W(s, 'Supervisor/2', 'PID/3');          % 균형 모드 (적분 켜기)
W(s, 'PID/1', 'ModeSwitch/1');
W(s, 'Supervisor/2', 'ModeSwitch/2');
W(s, 'Supervisor/3', 'ModeSwitch/3');
W(s, 'ModeSwitch/1', 'Vlimit/1');
W(s, 'Vlimit/1', 'u/1');
W(s, 'Supervisor/1', 'mode/1');
if digital
    W(s, 'Vlimit/1', 'u_prev/1');
else
    % 연속 신호를 이산 블록에 넣으려면 먼저 샘플링해야 한다
    B(s, 'Discrete/Zero-Order Hold', 'Hold_u', [850 480 880 510], 'SampleTime','P.Ts');
    W(s, 'Vlimit/1', 'Hold_u/1');
    W(s, 'Hold_u/1', 'u_prev/1');
end
end

% ---------- 측정: 아날로그 (이상적인 센서) ----------
function build_measure_analog(s)
measure_ports(s);
W(s, 'RefErr/1', 'Wrap1/1');
W(s, 'Wrap3/1', 'phi/1');
W(s, 'States/2', 'phid/1');
W(s, 'States/4', 'w/1');
B(s, 'Sinks/Terminator', 'NoAlpha', [140 330 160 350]);
W(s, 'States/3', 'NoAlpha/1');
end

% ---------- 측정: 디지털 (엔코더 분해능 + 차분 + 저역통과 필터) ----------
function build_measure_digital(s)
measure_ports(s);
B(s, 'Discrete/Zero-Order Hold', 'SampleP', [290 60 320 90], 'SampleTime','P.Ts');
B(s, 'Discontinuities/Quantizer', 'EncoderP', [350 60 390 90], 'QuantizationInterval','P.qp');
B(s, 'Discrete/Zero-Order Hold', 'SampleW', [290 360 320 390], 'SampleTime','P.Ts');
B(s, 'Discontinuities/Quantizer', 'EncoderW', [350 360 390 390], 'QuantizationInterval','P.qw');
W(s, 'RefErr/1', 'SampleP/1');
W(s, 'SampleP/1', 'EncoderP/1');
W(s, 'EncoderP/1', 'Wrap1/1');
W(s, 'Wrap3/1', 'phi/1');
W(s, 'States/3', 'SampleW/1');
% 실제 속도는 엔코더로 잴 수 없으므로 쓰지 않는다 (아래에서 차분으로 계산)
B(s, 'Sinks/Terminator', 'NoPhid', [140 330 160 350]);
B(s, 'Sinks/Terminator', 'NoAlphaDot', [140 370 160 390]);
W(s, 'States/2', 'NoPhid/1');
W(s, 'States/4', 'NoAlphaDot/1');
W(s, 'SampleW/1', 'EncoderW/1');
speed(s, 'P', 'EncoderP/1', 'P.ap', 'P.qp*round((P.phi0+P.ref_err)/P.qp)', 200);
speed(s, 'W', 'EncoderW/1', 'P.aw', '0', 440);
W(s, 'SpeedP/1', 'phid/1');
W(s, 'SpeedW/1', 'w/1');
end

function measure_ports(s)
inport(s, 'x', [20 205 50 225]);
outport(s, 'phi',  [1000 60 1030 80]);
outport(s, 'phid', [1000 210 1030 230]);
outport(s, 'w',    [1000 450 1030 470]);
B(s, 'Signal Routing/Demux', 'States', [90 120 95 310], 'Outputs','5');
B(s, 'Sinks/Terminator', 'NoCurrent', [140 290 160 310]);      % 전류는 측정하지 않는다
W(s, 'x/1', 'States/1');
W(s, 'States/5', 'NoCurrent/1');
B(s, 'Math Operations/Bias', 'RefErr', [200 60 250 90], 'Bias','P.ref_err');
W(s, 'States/1', 'RefErr/1');
% 각도를 -pi ~ pi 로: mod(phi + pi, 2*pi) - pi
B(s, 'Math Operations/Bias', 'Wrap1', [450 60 500 90], 'Bias','pi');
B(s, 'Sources/Constant', 'TwoPi', [450 120 500 150], 'Value','2*pi');
B(s, 'Math Operations/Math Function', 'Wrap2', [540 60 580 110], 'Operator','mod');
B(s, 'Math Operations/Bias', 'Wrap3', [620 60 670 90], 'Bias','-pi');
W(s, 'Wrap1/1', 'Wrap2/1');
W(s, 'TwoPi/1', 'Wrap2/2');
W(s, 'Wrap2/1', 'Wrap3/1');
end

function speed(s, n, src, a, ic, y)
% 속도 = 차분 / Ts, 그 다음 1차 저역통과 필터  v[k] = v[k-1] + a*(차분/Ts - v[k-1])
B(s, 'Discrete/Unit Delay', ['Prev' n], [450 y+40 480 y+70], 'InitialCondition',ic, 'SampleTime','P.Ts');
B(s, 'Math Operations/Sum', ['Diff' n], [520 y 550 y+30], 'Inputs','+-');
gain(s, ['PerTs' n], '1/P.Ts', [580 y 620 y+30]);
B(s, 'Math Operations/Sum', ['Err' n], [660 y 690 y+30], 'Inputs','+-');
gain(s, ['Lpf' n], a, [720 y 760 y+30]);
B(s, 'Math Operations/Sum', ['Speed' n], [800 y 830 y+30], 'Inputs','++');
B(s, 'Discrete/Unit Delay', ['SpeedPrev' n], [800 y+50 830 y+80], 'InitialCondition','0', 'SampleTime','P.Ts');
W(s, src, ['Diff' n '/1']);
W(s, src, ['Prev' n '/1']);
W(s, ['Prev' n '/1'], ['Diff' n '/2']);
W(s, ['Diff' n '/1'], ['PerTs' n '/1']);
W(s, ['PerTs' n '/1'], ['Err' n '/1']);
W(s, ['SpeedPrev' n '/1'], ['Err' n '/2']);
W(s, ['Err' n '/1'], ['Lpf' n '/1']);
W(s, ['Lpf' n '/1'], ['Speed' n '/1']);
W(s, ['SpeedPrev' n '/1'], ['Speed' n '/2']);
W(s, ['Speed' n '/1'], ['SpeedPrev' n '/1']);
end

% ======================================================================
% 균형 PID. 입력 1 phi, 2 휠 속도, 3 균형 모드(0/1)   출력 u (제한 전)
function pid_ports(s)
inport(s, 'phi', [20 60 50 80]);
inport(s, 'w',   [20 420 50 440]);
inport(s, 'bal', [20 220 50 240]);
outport(s, 'u_pid', [800 180 830 200]);
gain(s, 'P_gain', 'P.Kp', [140 55 200 85]);
gain(s, 'D_gain', 'P.Kd', [140 300 200 330]);
B(s, 'Math Operations/Sum', 'D_err', [240 300 270 340], 'Inputs','+-');
gain(s, 'N_gain', 'P.N', [310 300 360 330]);
gain(s, 'WheelSpeedFB', 'P.Kw', [140 415 200 445]);
B(s, 'Math Operations/Sum', 'AddAll', [700 120 730 260], 'Inputs','++++');
W(s, 'phi/1', 'P_gain/1');
W(s, 'phi/1', 'D_gain/1');
W(s, 'D_gain/1', 'D_err/1');
W(s, 'D_err/1', 'N_gain/1');
W(s, 'w/1', 'WheelSpeedFB/1');
W(s, 'P_gain/1', 'AddAll/1');
W(s, 'N_gain/1', 'AddAll/3');
W(s, 'WheelSpeedFB/1', 'AddAll/4');
W(s, 'AddAll/1', 'u_pid/1');
end

% ---------- 아날로그: u = P*phi + I*∫phi + D*N*s/(s+N)*phi + Kw*w ----------
function build_pid_analog(s)
pid_ports(s);
gain(s, 'I_gain', 'P.Ki', [140 135 200 165]);
B(s, 'Logic and Bit Operations/Logical Operator', 'NotBal', [140 215 180 245], 'Operator','NOT');
B(s, 'Continuous/Integrator', 'I_int', [300 135 340 185], 'InitialCondition','0', 'ExternalReset','level', ...
    'LimitOutput','on', 'UpperSaturationLimit','P.Ilim', 'LowerSaturationLimit','-P.Ilim');
integ(s, 'D_filter', 'P.Kd*(mod(P.phi0+P.ref_err+pi,2*pi)-pi)', [420 360 460 400]);
W(s, 'phi/1', 'I_gain/1');
W(s, 'I_gain/1', 'I_int/1');
W(s, 'bal/1', 'NotBal/1');
W(s, 'NotBal/1', 'I_int/2');            % 균형 모드가 아니면 적분을 0 으로
W(s, 'I_int/1', 'AddAll/2');
W(s, 'N_gain/1', 'D_filter/1');
W(s, 'D_filter/1', 'D_err/2');
end

% ---------- 디지털 (Forward Euler). control.c 의 pid_law() 와 한 줄씩 대응 ----------
%   d[k]   = N*(D*phi[k] - f[k])
%   u[k]   = P*phi[k] + i[k] + d[k] + Kw*w[k]
%   i[k+1] = 제한(i[k] + I*Ts*phi[k])   (균형 모드가 아니면 0)
%   f[k+1] = f[k] + Ts*d[k]
function build_pid_digital(s)
pid_ports(s);
gain(s, 'I_Ts', 'P.Ki*P.Ts', [140 135 200 165]);
B(s, 'Math Operations/Sum', 'I_add', [240 135 270 175], 'Inputs','++');
B(s, 'Discontinuities/Saturation', 'I_limit', [310 140 350 170], 'UpperLimit','P.Ilim', 'LowerLimit','-P.Ilim');
B(s, 'Math Operations/Product', 'I_on', [390 140 420 180], 'Inputs','2');
B(s, 'Discrete/Unit Delay', 'i_k', [460 145 490 175], 'InitialCondition','0', 'SampleTime','P.Ts');
gain(s, 'D_Ts', 'P.Ts', [400 360 440 390]);
B(s, 'Math Operations/Sum', 'F_add', [480 360 510 400], 'Inputs','++');
B(s, 'Discrete/Unit Delay', 'f_k', [550 365 580 395], 'InitialCondition','P.Kd*(mod(P.phi0+P.ref_err+pi,2*pi)-pi)', 'SampleTime','P.Ts');
W(s, 'phi/1', 'I_Ts/1');
W(s, 'I_Ts/1', 'I_add/1');
W(s, 'i_k/1', 'I_add/2');
W(s, 'I_add/1', 'I_limit/1');
W(s, 'I_limit/1', 'I_on/1');
W(s, 'bal/1', 'I_on/2');
W(s, 'I_on/1', 'i_k/1');
W(s, 'i_k/1', 'AddAll/2');
W(s, 'N_gain/1', 'D_Ts/1');
W(s, 'D_Ts/1', 'F_add/1');
W(s, 'f_k/1', 'F_add/2');
W(s, 'F_add/1', 'f_k/1');
W(s, 'f_k/1', 'D_err/2');
end

% ======================================================================
% 풀어 그린 PID 와 발표자료에서 쓴 내장 PID Controller 블록이 같은 값을 내는지 검사
function build_check(mdl, here)
start_model(mdl);
P = rwp_real_params();
P.Kw = 0; P.Ilim = 1e6; P.phi0 = 0;       % 발표자료의 PID 조건
assignin(get_param(mdl, 'ModelWorkspace'), 'P', P);
set_param(mdl, 'StopTime', '2');
B(mdl, 'Sources/Sine Wave', 'phi_test', [30 100 60 130], 'Amplitude','0.05', 'Frequency','15', 'SampleTime','P.Ts');
B(mdl, 'Sources/Constant', 'w0', [30 160 60 190], 'Value','0');
B(mdl, 'Sources/Constant', 'bal1', [30 220 60 250], 'Value','1');
S(mdl, 'PID', [150 90 270 250]);
build_pid_digital([mdl '/PID']);
B(mdl, 'Continuous/PID Controller', 'BuiltIn', [150 300 270 360], 'Controller','PID', ...
    'P','P.Kp', 'I','P.Ki', 'D','P.Kd', 'N','P.N');
set_param([mdl '/BuiltIn'], 'TimeDomain','Discrete-time');
set_param([mdl '/BuiltIn'], 'SampleTime','P.Ts', 'IntegratorMethod','Forward Euler', 'FilterMethod','Forward Euler');
B(mdl, 'Math Operations/Sum', 'Diff', [340 150 370 190], 'Inputs','+-');
B(mdl, 'Sinks/To Workspace', 'Log_d', [420 155 500 185], 'VariableName','d_log', 'SaveFormat','Timeseries', 'SampleTime','P.Ts');
W(mdl, 'phi_test/1', 'PID/1');
W(mdl, 'w0/1', 'PID/2');
W(mdl, 'bal1/1', 'PID/3');
W(mdl, 'phi_test/1', 'BuiltIn/1');
W(mdl, 'PID/1', 'Diff/1');
W(mdl, 'BuiltIn/1', 'Diff/2');
W(mdl, 'Diff/1', 'Log_d/1');
finish_model(mdl, here);
end

% ======================================================================
% 블록 추가 도우미
function B(s, lib, name, pos, varargin)
add_block(['simulink/' lib], [s '/' name], 'Position', pos, varargin{:});
end

function S(s, name, pos)                                % 빈 서브시스템
b = [s '/' name];
add_block('simulink/Ports & Subsystems/Subsystem', b, 'Position', pos);
delete_line(b, 'In1/1', 'Out1/1');
delete_block([b '/In1']);
delete_block([b '/Out1']);
end

function W(s, a, b)
add_line(s, a, b, 'autorouting','on');
end

function gain(s, name, value, pos)
B(s, 'Math Operations/Gain', name, pos, 'Gain', value);
end

function integ(s, name, ic, pos)
B(s, 'Continuous/Integrator', name, pos, 'InitialCondition', ic);
end

function inport(s, name, pos)
B(s, 'Ports & Subsystems/In1', name, pos);
end

function outport(s, name, pos)
B(s, 'Ports & Subsystems/Out1', name, pos);
end

function set_function_code(blk, file)
% MATLAB Function 블록에 코드 넣기. MATLAB 버전에 따라 방법이 다르다.
code = fileread(fullfile(fileparts(mfilename('fullpath')), file));
try
    cfg = get_param(blk, 'MATLABFunctionConfiguration');    % R2021b 이상
    cfg.FunctionScript = code;
catch
    try
        chart = find(sfroot, '-isa','Stateflow.EMChart', 'Path',blk);
        chart.Script = code;
    catch err
        error(['MATLAB Function 블록에 코드를 넣지 못했습니다 (%s).\n' ...
               'README.md 의 "자동 생성이 안 될 때" 를 보세요.'], err.message);
    end
end
end
