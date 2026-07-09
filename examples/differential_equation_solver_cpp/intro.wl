(* ::Package:: *)

(* ::Subsection::Closed:: *)
(*prepare*)


(*in this notebook, we show how to use the cpp differential equation solver with user-provided differential equations and boundary conditions*)


(*first load the package DESolver.m, which is designed for solving differential equations numerically*)
SetDirectory @ DirectoryName @ If[$FrontEnd === Null, $InputFileName, NotebookFileName[]];
Get[FileNameJoin[{"..", "..", "diffeq_solver/DESolver.m"}]];


(*differential equations for 'masters' w.r.t. eta*)
(*we have fixed eps to be 101/9999900, since the solver only works with numerical eps values*)
(*the full eps-dependence can be restored by sampling over the eps space*)
de1 = Get["input_files/diffeq"] /. eps -> 101/9999900;


(*corresponding boundary conditions at a regular point eta = 1/2*)
(*the boundary condition is provided as a list, whose length is just the number of integrals in the DE system*)
(*Note since eps has been fixed to numbers, the boundary conditions here are just some numbers, rather than eps-expansions*)
point = 1/2;
bc1 = Get["input_files/boundary"];


(* GetPolesExact: get exact pole list from DE matrix *)
(*the red point is our boundary point*)
polelist = GetPolesExact[de1]
polesplot = ComplexListPlot[polelist];
bcplot = ComplexListPlot[{1/2}, PlotStyle -> Red];
Show[polesplot, bcplot]


(*don't forget to set the options, which is necessary for the solver to function properly*)
SetDefaultOptions[];
SetGlobalOptions["WorkingPre" -> 180]; (*working precision*)
SetExpansionOptions["XOrder" -> 360]; (*truncated order*)


(* ::Subsection::Closed:: *)
(*run from eta = 1/2 to eta = 0 (WSTP)*)


(*in this section we show how to use the boundary condition at eta = 1/2 to obtian the asymptotic expansions near eta = 0*)
(*the strategy is to first run the differential equation to obtain the result at some point, which is close enough to eta = 0*)
(*and then perform a matching at that point to solve the asymptotic expansions at eta = 0*)


(*let's use this point as our matching point, which is close enough to eta = 0*)
(*the green point is our destination*)
pleft = 1/2 * Min[Abs[Select[polelist, # =!= 0&]]]
desplot = ComplexListPlot[{pleft}, PlotStyle -> Green];
Show[polesplot, bcplot, desplot]


(*it can be seen there is a singularity along the path connecting the boundary point and the destination*)
(*so we need to perform a contour defomation*)
(* RunSegment[polelist, x0, x1]: generate a straight regular path that is able to connects x0 and x1. requires: no singularity appears along the path*)
run1 = RunSegment[polelist, point, 3/10 - I/5];
run2 = RunSegment[polelist, 3/10 - I/5, pleft];
run1run2plot = ComplexListPlot[{run1, run2}, PlotStyle -> Orange];
Show[polesplot, run1run2plot, PlotRange -> {{-0.1, 0.6}, {-0.2, 0.2}}]


(* run the system from eta = 'point' to eta = 'pleft', using run1 and run2 *)
LoadSystem["run1run2", de1, bc1, point];
RegularRun["run1run2", run1];
RegularRun["run1run2", run2];


(*the results are stored in BC["run1run2"]*)
res["run1run2"] = BC["run1run2"];


Put[res["run1run2"], "wstp_run1run2"];


(*alternatively, we can use RunSegmentAnyway[polelist, x0, x1] to generate a regular path that is able to connects x0 and x1. 
singularities are allowed, but the direction of contour deformation is randomly chosen*)
runany = RunSegmentAnyway[polelist, point, pleft];
runanyplot = ComplexListPlot[runany, PlotStyle -> Orange];
Show[polesplot, runanyplot, PlotRange -> {{-0.1, 0.6}, {-0.2, 0.2}}]


(* run the system again using runany *)
LoadSystem["runany", de1, bc1, point];
RegularRun["runany", runany];
res["runany"] = BC["runany"];
Put[res["runany"], "wstp_runany"];


(*check the two results*)
(*this implies the poles along the integration path are pseudo-singularities*)
Max[N[Abs[res["run1run2"]/res["runany"] - 1]]]


(* another possible way to perform the running is through matching*)
(*MatchingSegmentAnyway[poles, x0, x1]: generates a list of matching points and a list of expansion points that can be used to connect x0 and x1; contour deformation is determined randomly*)
(*if the user wants to customize the path, MatchingSegment can be used*)
(*red points: matching points; green ones: expansion points*)
{mleft, eleft} = MatchingSegmentAnyway[polelist, point, pleft];
matchingplot = ComplexListPlot[{mleft, eleft}, PlotStyle -> {Red, Green}];
Show[polesplot, matchingplot, PlotRange -> {{-0.1, 0.6}, {-0.2, 0.2}}]


(* run again using  RegularRunMatching*)
LoadSystem["matching", de1, bc1, point];
RegularRunMatching["matching", mleft, eleft];
res["matching"] = BC["matching"];
Put[res["matching"], "wstp_matching"];


(*check the results against runany*)
Max[N[Abs[res["matching"]/res["runany"] - 1]]]


(*now we are able to solve the asymptotic expansions around eta = 0, using SolveAsyExp*)
(*the results can be read by AsyExp["matching"]*)
SolveAsyExp["matching"];
asyexp = AsyExp["matching"];


(*the explicit form of the asymptotic expansions for the integrals*)
explicit = Total /@ Map[EvaluateAsymptoticExpansion[#, eta]&, asyexp, {2}];
short = explicit /. Power[eta, n_] :> 0 /; IntegerQ[n] && n > 10 // N


ClearSystem["run1run2"];
ClearSystem["runany"];
ClearSystem["matching"];


(* ::Subsection::Closed:: *)
(*'desolver' executable usage*)


(*the 'desolver' is a YAML-configuration-driven command-line executable*)
(*for convenience, we explain the basic usage of this executable in this mathematica notebook, 
but it should understood that it can be used outside the context of Mathematica*)


(*in this section we introduce the basic usage of the building block functions*)
(*these include regular expansion, regular matching, singular expansion and singular matching*)


(* ::Subsubsection::Closed:: *)
(*regular expansion*)


(* first take a look of the job file, for expansion at a regular point*)
ReadString["RegularExpansion/job.yaml"]


(*execute this job file *)
(*this will compute the Taylor expansion at eta = 1/2, which is our boundary point*)
Quiet[RunProcess[{"../../diffeq_solver/desolver", "RegularExpansion/job.yaml"}]];


(*read the results*)
yamlres = ToExpression[Import["RegularExpansion/sol", "Text"]];


(* this can also be achieved using WSTP function: CalcRegExp *)
LoadSystem["wstp", de1, bc1, point];
CalcRegExp["wstp"];
wstpres = RegExp["wstp"];


(*check the results*)
yamlres - wstpres // Flatten // DeleteDuplicates


ClearSystem["wstp"]


(* ::Subsubsection::Closed:: *)
(*regular matching*)


(*using the boundary condition at eta = 1/2, we are also able to solve the Taylor expansion at a nearby point (through matching), 
say ((64848229895+3339823786 \[ImaginaryI])-(5-2 \[ImaginaryI]) Sqrt[2056640331645487201])/146395578720, which is approximately 0.393985 + 0.0424058*I*)
ReadString["RegularMatching/job.yaml"]
Quiet[RunProcess[{"../../diffeq_solver/desolver", "RegularMatching/job.yaml"}]];
yamlres = ToExpression[Import["RegularMatching/sol", "Text"]];


(* using WSTP function: SolveRegExp *)
LoadSystem["wstp", de1, bc1, point];
SolveRegExp["wstp", ((64848229895+3339823786 I)-(5-2 I) Sqrt[2056640331645487201])/146395578720];
wstpres = RegExp["wstp"];


(*check the results*)
yamlres - wstpres // Flatten // DeleteDuplicates


ClearSystem["wstp"]


(* ::Subsubsection::Closed:: *)
(*singular matching*)


(*similarly, we can also do the matching to obtain expansions near a singular point*)
(*solve a singular expansion through matching: expansion point is 0, matching point is (1989977575-Sqrt[2056640331645487201])/7319778936, approximately 0.07594197091751487`*)
ReadString["SingularMatching/job.yaml"]
Quiet[RunProcess[{"../../diffeq_solver/desolver", "SingularMatching/job.yaml"}]];
yamlres = ToExpression[Import["SingularMatching/sol", "Text"]];


(* using WSTP *)
LoadSystem["wstp", de1, bc1, point];
RegularRun["wstp", RunSegmentAnyway[polelist, point, (1989977575-Sqrt[2056640331645487201])/7319778936]];
SolveAsyExp["wstp"];
wstpres = AsyExp["wstp"];


(*check the two expansions at eta = 1/2((1989977575-Sqrt[2056640331645487201])/7319778936)*)
Total /@ Map[EvaluateAsymptoticExpansion[#, 1/2((1989977575-Sqrt[2056640331645487201])/7319778936)]&, yamlres, {2}];
Total /@ Map[EvaluateAsymptoticExpansion[#, 1/2((1989977575-Sqrt[2056640331645487201])/7319778936)]&, wstpres, {2}];
% - %% // N // Abs // Max


ClearSystem["wstp"]


(* ::Subsubsection::Closed:: *)
(*singular expansion*)


(*finall, we show how to compute the expansion at a singular point, with boundary condition also at this point*)
(*users need to calculate the required boundary input using other methods, like method of region*)
(*in this section, we show how to obtian a list of required boundary input and how to compute the expansion once the boundary input is known*)


(*suppose we want to expand near eta = 0, and the boundary input is currently missing*)
LoadSystem["wstp", de1, Table[{}, Length[de1]], 0];


(* BoundaryInput[sysid, point]: find required boundary input at a point *)
(* BoundaryInput[sysid, point, eps0]: fit the regions in boundary input as linear functions of eps *)
(*BC[n, reg] means n-th integral region = reg is required*)
(*for example, "BC"[2,1-"eps"] means users need to prepare 1-eps region for the second integral*)
BoundaryInput["wstp", 0]
BoundaryInput["wstp", 0, 101/9999900]


(*suppose we have obtianed the required inputs and now just read it*)
(*the format for each single integral should be: {reg1 -> value1, reg2 -> value2, ...}*)
BC["wstp"] = Get["SingularGeneral/bcasy"];


(* calculate the asyexp at eta = 0 *)
CalcAsyExp["wstp"];
wstpres = AsyExp["wstp"];


(*alternatively, using YAML file*)
ReadString["SingularGeneral/job.yaml"]


(*for this job, two input file is required to characterize the boundary input: 'powers' and 'bmap'*)
(*can be obtained using DESolver`Private`ConvertGBCS*)
{powers, bmap} = DESolver`Private`ConvertGBCS[BC["wstp"]];
Put[powers, "SingularGeneral/powers"]
Put[bmap, "SingularGeneral/bmap"]


(*now execute*)
Quiet[RunProcess[{"../../diffeq_solver/desolver", "SingularGeneral/job.yaml"}]];
yamlres = ToExpression[Import["SingularGeneral/sol", "Text"]];


(*check the two expansions at eta = 1/2((1989977575-Sqrt[2056640331645487201])/7319778936)*)
Total /@ Map[EvaluateAsymptoticExpansion[#, 1/2((1989977575-Sqrt[2056640331645487201])/7319778936)]&, yamlres, {2}];
Total /@ Map[EvaluateAsymptoticExpansion[#, 1/2((1989977575-Sqrt[2056640331645487201])/7319778936)]&, wstpres, {2}];
% - %% // N // Abs // Max


ClearSystem["wstp"]




