(* ::Package:: *)

(*load the package*)
current = If[$FrontEnd===Null,$InputFileName,NotebookFileName[]]//DirectoryName;
Get[FileNameJoin[{current, "..", "..", "AMFlow.m"}]];


(*set ibp reducer, could be "FiniteFlow+LiteRed" or "Kira"*)
SetReductionOptions["IBPReducer" -> "Kira"];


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


(*SetAMFOptions["EndingScheme" \[Rule] {keyword1, keyword2,...}], default (built-in) keywords: {"Tradition", "Cutkosky", "SingleMass"}*)
(*each keyword corresponds to an ending scheme, which will define a type of ending system*)
(*"Tradition": the ending systems are either single-mass vacuum integrals or pure phase-space volumes*)
(*"Cutkosky": pure phase-space volumes will be transformed to loop integrals using Cutkosky rules*)
(*"SingleMass": single-mass vacuum integrals will be transformed to p-integrals*)
(*so by default, we won't need to input any boundary integrals. The ending systems are trivial (0-loop).*)
(*By changing this option, users are able to build their own functions (namely AMFEndingQ and AMFSystemMaster) to determine which system should be seen as an ending system*)
keyword = "usr";
SetAMFOptions["EndingScheme" -> {keyword}];


(*AMFEndingQ[masters, keyword] judges whether the system is an ending system. True means an ending and False means not an ending.*)
(*AMFEndingQ[masters, {keyword1, keyword2,...}] judges the system by the list of keywords in sequence and returns False if any one of the keywords yields False*)
(*built-in keywords: "Tradition", "Cutkosky", "SingleMass"*)
(*here we just mandatorily treat systems with two propagators as ending systems*)
(*for other systems, we use the common regulation*)
AMFEndingQ[masters_, keyword]:=If[Length[GetTopPosition[masters]]===2, True, AMFEndingQ[masters, {"Tradition", "Cutkosky", "SingleMass"}]];


(*AMFSystemMaster[masters, direction, sysid, keyword] sets up system with the scheme specified by keyword, works if AMFEndingQ[masters, keyword] yields False*)
(*built-in keywords: "Tradition", "Cutkosky", "SingleMass"*)
(*here we use the common regulation*)
AMFSystemMaster[masters_, direction_, sysid_, keyword]:=AMFSystemMaster[masters, direction, sysid, {"Tradition", "Cutkosky", "SingleMass"}];


(*define a working directory*)
$AMFDirectory = CacheDirectory["amflow"]


(*set up all differential systems*)
sysids = AMFAllSystem[masters]


(*automatically define the list of eps-values, truncated order and working precision for numerical evaluations*)
precision = 50;
epsorder = 5;
{epslist, xorder, wkpre} = GenerateNumericalConfig[precision, epsorder];
SetAMFOptions["XOrder" -> xorder, "WorkingPre" -> wkpre]


(*check the structure of systems and ending systems*)
headsysid = sysids[[1]];
amftree = AMFSystemTree[headsysid]
ending = AMFEndingSystem[headsysid]
info = AMFGetSystemInfo/@ending


(*sysid=3, boundary integral j[box1] is trivial, no input is needed*)
(*sysid=2, boundary integral j[box1,1,0,1,0] is a t-channel massless bubble, whose expression is Gamma[1-eps]^2Gamma[eps]/Gamma[2-2eps]*)
AMFInputBoundary[2, {j[box1,1,0,1,0] -> Gamma[1-eps]^2*Gamma[eps]/Gamma[2-2eps]/.eps->epslist}]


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
