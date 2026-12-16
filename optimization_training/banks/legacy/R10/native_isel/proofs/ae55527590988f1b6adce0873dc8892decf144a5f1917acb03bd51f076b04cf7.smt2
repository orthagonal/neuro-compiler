(set-logic QF_BV)
(assert (not (and true (= ((_ sign_extend 32) (_ bv4 32)) (_ bv4 64)))))
(check-sat)
