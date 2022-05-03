(* ::Package:: *)

(*load the package*)
current = If[$FrontEnd===Null,$InputFileName,NotebookFileName[]]//DirectoryName;
Get[FileNameJoin[{current, "..", "..", "AMFlow.m"}]];


(*set ibp reducer, could be "FiniteFlow+LiteRed" or "Kira"*)
(*SetReductionOptions["IBPReducer" -> "Kira"];*)


(*configuration of box*)
AMFlowInfo["Family"] = box1;
AMFlowInfo["Loop"] = {l};
AMFlowInfo["Leg"] = {p1, p2, p3, p4};
AMFlowInfo["Conservation"] = {p4 -> -p1-p2-p3};
AMFlowInfo["Replacement"] = {p1^2 -> 0, p2^2 -> 0, p3^2 -> 0, p4^2 -> 0, (p1+p2)^2 -> s, (p1+p3)^2 -> t};
AMFlowInfo["Propagator"] = {l^2, (l+p1)^2, (l+p1+p2)^2, (l+p1+p2+p4)^2};
AMFlowInfo["Cut"] = {0, 0, 0, 0};
AMFlowInfo["Numeric"] = {s -> 100, t -> -1};
AMFlowInfo["NThread"] = 4;


(*reduce target integrals to preferred master integrals*)
target = {j[box1,2,0,1,0], j[box1,-2,1,1,2], j[box1,1,2,2,1]};
preferred = {};
{masters, rules} = BlackBoxReduce[target, preferred];


(*"Ending" \[Rule] "Automatic" by default*)
(*By switching to "Manual", users are able to define their own boundary integrals*)
SetAMFOptions["Ending" -> "Manual"]


(*define a working directory*)
$AMFDirectory = CacheDirectory["amflow"]


(*set up all differential systems*)
sysids = AMFAllSystem[masters]


(*automatically define the list of eps-values, truncated order and working precision for numerical evaluations*)
precision = 50;
epsorder = 5;
{epslist, xorder, wkpre} = GenerateNumericalConfig[precision, epsorder];
SetAMFOptions["XOrder" -> xorder, "WorkingPre" -> wkpre]


(*check which boundary integrals are needed*)
systems = BoundaryNeededSystem[]
bcinfo = NeededBoundary/@systems


(*it can be seen from bcinfo that each boundary integral of the two systems is simply an one-loop tadpole, whose result is -Gamma[eps-1]*)
InputBoundary[systems[[1]], Thread[bcinfo[[1,2]] -> {-Gamma[-1+epslist]}]]
InputBoundary[systems[[2]], Thread[bcinfo[[2,2]] -> {-Gamma[-1+epslist]}]]


(*evaluate the systems to obtain numerical results*)
sol = AMFAllSolution[epslist, sysids];


(*fit the expansion of master integrals and obtain final results for target integrals*)
leading = -2;
values = Transpose@MapThread[(Values[rules]/.eps->#1) . #2&, {epslist, Transpose[masters/.sol]}];
exp = FitEps[epslist, #, leading]&/@values;
final = Thread[Keys[rules] -> Chop@N[Normal@Series[exp, {eps, 0, leading+epsorder}], precision]];


(*save the results*)
Put[final, FileNameJoin[{current, "final"}]];


(*delete the working directory*)
DeleteDir[$AMFDirectory]


Quit[];
