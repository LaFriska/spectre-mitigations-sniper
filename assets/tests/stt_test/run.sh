$SNIPER_ROOT/run-sniper -n 1 --frontend=pin --roi -c gainestown -c rob -c Baseline -d ./stt_test_results/Baseline/test$1 -- ./t$1
$SNIPER_ROOT/run-sniper -n 1 --frontend=pin --roi -c gainestown -c rob -c STT -d ./stt_test_results/STT/test$1 -- ./t$1
iblame -d stt_test_results/STT/test$1/ -n accessor_blame.csv -b t$1 -s stt_test_results/STT/test$1/
iblame -d stt_test_results/STT/test$1/ -n transmitter_blame.csv -b t$1 -s stt_test_results/STT/test$1/

