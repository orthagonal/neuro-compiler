(set-logic QF_BV)
(assert (not (and true (= (_ bv32 64) (_ bv32 64)))))
(check-sat)
