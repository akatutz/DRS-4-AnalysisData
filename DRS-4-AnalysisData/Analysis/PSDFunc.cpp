void PSDFunc(TH1D *h, double *Arg){

 double short_gate;
 double long_gate;
 double Q_ratio;
 double E;
 double Q_ratio_new;
 double pulse_height;


 //loop for finding peak///
// pulse_height=0.;
// pulse_height = h->GetMaximum();
 
 TAxis *axis = h->GetXaxis();
 double bin_width=0.;

 
 int bin_low_LG = 1;
 int bin_up_LG = 300;              //bin, NOT time
 int bin_low_SG = 70;             //bin, NOT time  
 
 //Finding pulse_height
 pulse_height=0.;
 double temp=0.;
 for(int i = bin_low_LG; i<bin_up_LG+1; i++){ //bin = x*2
   temp=h->GetBinContent(i+1);
   if (temp>pulse_height) pulse_height=temp;
 }
 
 //calculate Long gate
 long_gate =0.;
 for(int i = bin_low_LG; i<bin_up_LG+1; i++){ //bin = x*2
 //  bin_width = axis->GetBinWidth(i);
 // long_gate = long_gate + h->GetBinContent(i+1)*bin_width;
 long_gate = long_gate + h->GetBinContent(i+1);
 }
 
 //calculate Short gate
 short_gate =0.;
 for(int i =  bin_low_SG; i<bin_up_LG+1; i++){
 //  bin_width = axis->GetBinWidth(i);
 //  short_gate = short_gate + h->GetBinContent(i)*bin_width;
 short_gate = short_gate + h->GetBinContent(i);
 }
 
 //calculate Q ratio
 Q_ratio = short_gate/long_gate;

 //calculate Short gate new
 short_gate =0.;
 for(int i =  bin_low_LG; i<bin_low_SG+1; i++){
 //  bin_width = axis->GetBinWidth(i);
 //  short_gate = short_gate + h->GetBinContent(i)*bin_width;
 short_gate = short_gate + h->GetBinContent(i);
 }

 Q_ratio_new = (long_gate - short_gate)/long_gate;

 
 //Calculate energy
 E = 71.744*long_gate+17.307; //depend on database
 
 //Assign result to Arg
  Arg[0] = short_gate;
  Arg[1] = long_gate;
  Arg[2] = Q_ratio;
  Arg[3] = E;
  Arg[4] = Q_ratio_new;
  Arg[5] = pulse_height;   

}
