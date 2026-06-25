(* ::Package:: *)

(* ::Subsection::Closed:: *)
(*prepare*)


(*load the package DESolver.m, which is designed for solving differential equations numerically*)
current = DirectoryName @ If[$FrontEnd === Null, $InputFileName, NotebookFileName[]];
SetDirectory[current];
Get[FileNameJoin[{current, "..", "..", "diffeq_solver/DESolver.m"}]];


(*a list of epsilon values, which is used to reconstruct the epsilon-expansions through numerical fit*)
(*in this notebook, we take the computation at eps = epslist[[1]] as an example*)
epslist = Get["input_files/epslist"];
(*a list of master integrals*)
masters = Get["input_files/masters"];
(*differential equations for 'masters' w.r.t. eta*)
diffeq = Get["input_files/diffeq"];
(*boundary conditions at eta = point, which is 1/2 in this example*)
point = Get["input_files/point"];
(*'boundary' is a two-dimensional data, whose size is #masters * #epslist; each column corresponds to an eps value*)
boundary = (masters /. Get["input_files/input"]);


(*necessary, set the options for numerical solving*)
SetDefaultOptions[];
SetGlobalOptions["WorkingPre" -> 180]; (*working precision*)
SetExpansionOptions["XOrder" -> 360]; (*truncated order*)


(*configure the system at eps = epslist[[1]]*)
de1 = diffeq /. eps -> epslist[[1]];
bc1 = boundary[[All, 1]];


(* GetPolesExact: get exact pole list from DE matrix *)
polelist = GetPolesExact[de1]
ComplexListPlot[polelist]


(* ::Subsection::Closed:: *)
(*run from eta = 1/2 to eta = 0 (WSTP)*)


(*let use this point as our final matching point, which is close enough to eta = 0 to perform the matching*)
pleft = 1/2 * Min[Abs[Select[polelist, # =!= 0&]]]


(* RunSegment[polelist, x0, x1]: generate a straight regular path that is able to connects x0 and x1. requires: no singularity appears along the path*)
run1 = RunSegment[polelist, point, 3/10 - I/5];
run2 = RunSegment[polelist, 3/10 - I/5, pleft];
ComplexListPlot[{run1, run2}]


(* run the system from eta = 'point' to eta = 'pleft', using run1 and run2 *)
LoadSystem["run1run2", diffeq /. eps -> epslist[[1]], boundary[[All, 1]], point];
RegularRun["run1run2", run1];
RegularRun["run1run2", run2];


(*the results are stored in BC["run1run2"]*)
res["run1run2"] = BC["run1run2"];


(*alternatively, we can use RunSegmentAnyway[polelist, x0, x1]: generate a regular path that is able to connects x0 and x1. 
singularities are allowed, but the direction of contour deformation is randomly chosen*)
runany = RunSegmentAnyway[polelist, point, pleft];
ComplexListPlot[runany]


(* run the system again using runany *)
LoadSystem["runany", de1, bc1, point];
RegularRun["runany", runany];
res["runany"] = BC["runany"];


(*check the two results*)
(*this implies the poles along the integration path are pseudo-singularities*)
N[Abs[res["run1run2"]/res["runany"] - 1]]


(* another possible way to perform the running is through matching*)
(*MatchingSegmentAnyway[poles, x0, x1]: generates a list of matching points and a list of expansion points that can be used to connect x0 and x1*)
(*red points: matching points; blue ones: expansion points*)
{mleft, eleft} = MatchingSegmentAnyway[polelist, point, pleft];
Show[ComplexListPlot[mleft, PlotStyle -> Red], ComplexListPlot[eleft]]


(* run again using  RegularRunMatching*)
LoadSystem["matching", de1, bc1, point];
RegularRunMatching["matching", mleft, eleft];
res["matching"] = BC["matching"];


(*check the results against runany*)
N[Abs[res["matching"]/res["runany"] - 1]]


(*now we are able to solve the asymptotic expansions around eta = 0*)
SolveAsyExp["matching"];
asyexp = AsyExp["matching"];


ClearSystem["run1run2"];
ClearSystem["runany"];
ClearSystem["matching"];


(* ::Subsection::Closed:: *)
(*'desolver' executable usage*)


(*the 'desolver' is a YAML-configuration-driven command-line executable*)
(*for convenience, we explain the basic usage of this executable in this mathematica notebook, 
but it should understood that it can be used outside the context of Mathematica*)


(* ::Subsubsection::Closed:: *)
(*regular expansion*)


(* first take a look of the job file, for expansion at a regular point*)
ReadString["RegularExpansion/job.yaml"]


(*execute this job file *)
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


(*solve a regular expansion through matching is also available: expansion point is ((64848229895+3339823786 \[ImaginaryI])-(5-2 \[ImaginaryI]) Sqrt[2056640331645487201])/146395578720, matching point is 1/2*)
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


(*solve a singular expansion through matching: expansion point is 0, matching point is (1989977575-Sqrt[2056640331645487201])/7319778936*)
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
% - %% // N


ClearSystem["wstp"]


(* ::Subsubsection::Closed:: *)
(*singular expansion*)


(*expansion at a singular point (boundary also at this point) is a bit nontrivial*)
(*users need to calculate the required boundary input using other methods, like method of region*)
(*in this section, we show how to obtian a list of required boundary input and how to compute the expansion once the boundary input is known*)


(*suppose we want to expand near eta = 0, and the boundary input is currently missing*)
LoadSystem["wstp", de1, Table[{}, Length[de1]], 0];


(* BoundaryInput[sysid, point]: find required boundary input at a point *)
(* BoundaryInput[sysid, point, eps0]: fit the regions in boundary input as linear functions of eps *)
(*BC[n, reg] means n-th integral region = reg is required*)
(*for example, "BC"[2,1-"eps"] means users need to prepare 1-eps region for the second integral*)
BoundaryInput["wstp", 0]
BoundaryInput["wstp", 0, epslist[[1]]]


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
% - %% // N


ClearSystem["wstp"]



