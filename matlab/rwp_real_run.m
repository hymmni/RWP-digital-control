function r = rwp_real_run(mdl, P)
% 모델을 값 P 로 한 번 실행하고 결과를 보기 쉬운 구조체로 돌려준다.
load_system(fullfile(fileparts(mfilename('fullpath')), [mdl '.slx']));
in  = Simulink.SimulationInput(mdl);
in  = in.setVariable('P', P, 'Workspace', mdl);
in  = in.setModelParameter('StopTime', num2str(P.Tstop, 10));
out = sim(in);
x = out.x_log.Data;
r.t = out.x_log.Time(:);
if size(x,1) ~= numel(r.t), x = squeeze(x).'; end
r.phi = x(:,1);  r.phid = x(:,2);  r.w = x(:,4);
r.u    = interp1(out.u_log.Time(:),    squeeze(out.u_log.Data(:)),    r.t, 'previous', 'extrap');
r.mode = interp1(out.mode_log.Time(:), double(squeeze(out.mode_log.Data(:))), r.t, 'previous', 'extrap');
end
