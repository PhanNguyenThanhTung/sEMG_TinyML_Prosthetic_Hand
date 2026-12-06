// Auto-generated from firmware_esp32s3_ch2_demo/main/semg_model_universal.h
// Exact 15-tree CH2-only TinyML Random Forest mirror for scope.html RAW 1kHz mode
(function () {
    const NAMES = ["REST", "CLOSE", "OPEN"];
    const MEAN = [100.0, 80.0, 15000.0, 60.0, 50.721554, 40.616878, 5362.649746, 37.052453];
    const SCALE = [100.0, 80.0, 15000.0, 10.0, 15.269494, 11.371629, 1815.452174, 5.597826];
    const ZSCORE_SCALE = 1000.0;
    const TH_ZC = 15;
    const REST_RMS = 46.2;
    const MAX_RMS_CH1 = 109.9;
    const MAX_RMS_CH2 = 79.3;
    const SPEED_RATE = 5.0;

    function tree_0(features) {
        if (features[6] <= -626) {
        if (features[4] <= -649) {
            return 0;
        } else {
            if (features[5] <= -445) {
                return 1;
            } else {
                return 0;
            }
        }
    } else {
        if (features[6] <= 198) {
            if (features[7] <= 616) {
                if (features[6] <= 69) {
                    return 1;
                } else {
                    return 1;
                }
            } else {
                return 2;
            }
        } else {
            if (features[7] <= 258) {
                if (features[4] <= 444) {
                    return 2;
                } else {
                    return 2;
                }
            } else {
                if (features[7] <= 616) {
                    return 2;
                } else {
                    return 2;
                }
            }
        }
    }
    }
    function tree_1(features) {
        if (features[6] <= -704) {
        return 0;
    } else {
        if (features[6] <= 143) {
            if (features[7] <= 1151) {
                if (features[6] <= 84) {
                    return 1;
                } else {
                    return 1;
                }
            } else {
                return 2;
            }
        } else {
            if (features[7] <= 80) {
                if (features[7] <= -1260) {
                    return 1;
                } else {
                    return 2;
                }
            } else {
                if (features[6] <= 250) {
                    return 2;
                } else {
                    return 2;
                }
            }
        }
    }
    }
    function tree_2(features) {
        if (features[4] <= -649) {
        if (features[4] <= -714) {
            return 0;
        } else {
            return 0;
        }
    } else {
        if (features[6] <= 183) {
            if (features[5] <= -535) {
                if (features[5] <= -590) {
                    return 1;
                } else {
                    return 0;
                }
            } else {
                if (features[6] <= 66) {
                    return 1;
                } else {
                    return 1;
                }
            }
        } else {
            if (features[7] <= -1349) {
                return 1;
            } else {
                if (features[6] <= 247) {
                    return 2;
                } else {
                    return 2;
                }
            }
        }
    }
    }
    function tree_3(features) {
        if (features[4] <= -662) {
        if (features[4] <= -714) {
            return 0;
        } else {
            return 0;
        }
    } else {
        if (features[6] <= 60) {
            if (features[6] <= -739) {
                return 0;
            } else {
                if (features[6] <= 9) {
                    return 1;
                } else {
                    return 1;
                }
            }
        } else {
            if (features[7] <= 258) {
                if (features[5] <= 303) {
                    return 2;
                } else {
                    return 1;
                }
            } else {
                if (features[7] <= 973) {
                    return 2;
                } else {
                    return 2;
                }
            }
        }
    }
    }
    function tree_4(features) {
        if (features[6] <= -710) {
        return 0;
    } else {
        if (features[6] <= 125) {
            if (features[6] <= 10) {
                if (features[5] <= -541) {
                    return 1;
                } else {
                    return 1;
                }
            } else {
                if (features[4] <= 160) {
                    return 2;
                } else {
                    return 1;
                }
            }
        } else {
            if (features[7] <= -992) {
                if (features[4] <= 968) {
                    return 1;
                } else {
                    return 2;
                }
            } else {
                if (features[7] <= 973) {
                    return 2;
                } else {
                    return 2;
                }
            }
        }
    }
    }
    function tree_5(features) {
        if (features[6] <= -626) {
        if (features[4] <= -714) {
            return 0;
        } else {
            if (features[6] <= -722) {
                return 0;
            } else {
                return 0;
            }
        }
    } else {
        if (features[6] <= 211) {
            if (features[6] <= 14) {
                if (features[4] <= -454) {
                    return 1;
                } else {
                    return 1;
                }
            } else {
                if (features[5] <= 141) {
                    return 2;
                } else {
                    return 1;
                }
            }
        } else {
            if (features[7] <= -903) {
                return 1;
            } else {
                if (features[7] <= 80) {
                    return 2;
                } else {
                    return 2;
                }
            }
        }
    }
    }
    function tree_6(features) {
        if (features[6] <= -585) {
        if (features[4] <= -649) {
            return 0;
        } else {
            return 0;
        }
    } else {
        if (features[7] <= 80) {
            if (features[6] <= 166) {
                if (features[5] <= -535) {
                    return 1;
                } else {
                    return 1;
                }
            } else {
                if (features[5] <= 505) {
                    return 2;
                } else {
                    return 1;
                }
            }
        } else {
            if (features[4] <= -73) {
                if (features[6] <= -6) {
                    return 1;
                } else {
                    return 2;
                }
            } else {
                if (features[6] <= 250) {
                    return 1;
                } else {
                    return 2;
                }
            }
        }
    }
    }
    function tree_7(features) {
        if (features[6] <= -626) {
        if (features[6] <= -688) {
            return 0;
        } else {
            return 0;
        }
    } else {
        if (features[6] <= 125) {
            if (features[6] <= 10) {
                if (features[5] <= -541) {
                    return 1;
                } else {
                    return 1;
                }
            } else {
                if (features[5] <= 210) {
                    return 2;
                } else {
                    return 1;
                }
            }
        } else {
            if (features[7] <= -456) {
                if (features[6] <= 495) {
                    return 1;
                } else {
                    return 2;
                }
            } else {
                if (features[7] <= 973) {
                    return 2;
                } else {
                    return 2;
                }
            }
        }
    }
    }
    function tree_8(features) {
        if (features[6] <= -684) {
        return 0;
    } else {
        if (features[7] <= 437) {
            if (features[6] <= 166) {
                if (features[4] <= -567) {
                    return 1;
                } else {
                    return 1;
                }
            } else {
                if (features[7] <= -1349) {
                    return 1;
                } else {
                    return 2;
                }
            }
        } else {
            if (features[6] <= 0) {
                return 1;
            } else {
                if (features[7] <= 616) {
                    return 2;
                } else {
                    return 2;
                }
            }
        }
    }
    }
    function tree_9(features) {
        if (features[6] <= -677) {
        return 0;
    } else {
        if (features[6] <= 124) {
            if (features[7] <= 1151) {
                if (features[5] <= -424) {
                    return 1;
                } else {
                    return 1;
                }
            } else {
                return 2;
            }
        } else {
            if (features[6] <= 399) {
                if (features[5] <= 348) {
                    return 2;
                } else {
                    return 1;
                }
            } else {
                if (features[7] <= 80) {
                    return 2;
                } else {
                    return 2;
                }
            }
        }
    }
    }
    function tree_10(features) {
        if (features[6] <= -626) {
        if (features[6] <= -704) {
            return 0;
        } else {
            if (features[6] <= -654) {
                return 0;
            } else {
                return 0;
            }
        }
    } else {
        if (features[6] <= 127) {
            if (features[6] <= -585) {
                return 1;
            } else {
                if (features[7] <= 437) {
                    return 1;
                } else {
                    return 1;
                }
            }
        } else {
            if (features[7] <= 258) {
                if (features[6] <= 408) {
                    return 1;
                } else {
                    return 2;
                }
            } else {
                if (features[6] <= 247) {
                    return 2;
                } else {
                    return 2;
                }
            }
        }
    }
    }
    function tree_11(features) {
        if (features[6] <= -649) {
        if (features[6] <= -710) {
            return 0;
        } else {
            return 0;
        }
    } else {
        if (features[6] <= 166) {
            if (features[6] <= 18) {
                if (features[5] <= -495) {
                    return 1;
                } else {
                    return 1;
                }
            } else {
                if (features[4] <= 169) {
                    return 2;
                } else {
                    return 1;
                }
            }
        } else {
            if (features[7] <= 80) {
                if (features[5] <= 305) {
                    return 2;
                } else {
                    return 1;
                }
            } else {
                if (features[6] <= 247) {
                    return 2;
                } else {
                    return 2;
                }
            }
        }
    }
    }
    function tree_12(features) {
        if (features[6] <= -586) {
        if (features[4] <= -662) {
            return 0;
        } else {
            return 0;
        }
    } else {
        if (features[6] <= 131) {
            if (features[6] <= 14) {
                if (features[4] <= -454) {
                    return 1;
                } else {
                    return 1;
                }
            } else {
                if (features[5] <= 126) {
                    return 2;
                } else {
                    return 1;
                }
            }
        } else {
            if (features[6] <= 371) {
                if (features[5] <= 306) {
                    return 2;
                } else {
                    return 1;
                }
            } else {
                if (features[7] <= -99) {
                    return 2;
                } else {
                    return 2;
                }
            }
        }
    }
    }
    function tree_13(features) {
        if (features[6] <= -632) {
        if (features[5] <= -703) {
            return 0;
        } else {
            if (features[5] <= -566) {
                return 1;
            } else {
                return 0;
            }
        }
    } else {
        if (features[6] <= 124) {
            if (features[6] <= 17) {
                if (features[5] <= -494) {
                    return 1;
                } else {
                    return 1;
                }
            } else {
                if (features[5] <= 52) {
                    return 2;
                } else {
                    return 1;
                }
            }
        } else {
            if (features[7] <= 80) {
                if (features[5] <= 283) {
                    return 2;
                } else {
                    return 1;
                }
            } else {
                if (features[6] <= 247) {
                    return 2;
                } else {
                    return 2;
                }
            }
        }
    }
    }
    function tree_14(features) {
        if (features[6] <= -710) {
        return 0;
    } else {
        if (features[7] <= 258) {
            if (features[6] <= 117) {
                if (features[5] <= -423) {
                    return 1;
                } else {
                    return 1;
                }
            } else {
                if (features[5] <= 344) {
                    return 2;
                } else {
                    return 1;
                }
            }
        } else {
            if (features[6] <= 0) {
                return 1;
            } else {
                if (features[7] <= 794) {
                    return 2;
                } else {
                    return 2;
                }
            }
        }
    }
    }

    const TREES = [tree_0, tree_1, tree_2, tree_3, tree_4, tree_5, tree_6, tree_7, tree_8, tree_9, tree_10, tree_11, tree_12, tree_13, tree_14];
    const history = [0, 0, 0];
    let histIdx = 0;
    let handPos = 0.0;

    function computeCh2Features(samples200) {
        const n = samples200.length;
        let sumDc = 0;
        for (let i = 0; i < n; i++) sumDc += samples200[i];
        const dc = sumDc / n;
        let sumSq = 0, sumAbs = 0, wl = 0, zc = 0;
        for (let i = 0; i < n; i++) {
            const v = samples200[i] - dc;
            sumSq += v * v;
            sumAbs += Math.abs(v);
            if (i < n - 1) {
                const nxt = samples200[i + 1] - dc;
                const diff = Math.abs(nxt - v);
                wl += diff;
                if (v * nxt < 0 && diff > TH_ZC) zc += 1;
            }
        }
        return [Math.sqrt(sumSq / n), sumAbs / n, wl, zc];
    }

    function step(ch2Samples200, act1Frac, act2Frac) {
        const t0 = performance.now();
        const [rms, mav, wl, zc] = computeCh2Features(ch2Samples200);
        const raw8 = [0, 0, 0, 0, rms, mav, wl, zc];
        const scaled = [0, 0, 0, 0, 0, 0, 0, 0];
        for (let i = 4; i < 8; i++) {
            const sd = SCALE[i] > 1e-3 ? SCALE[i] : 1.0;
            let z = Math.round(((raw8[i] - MEAN[i]) / sd) * ZSCORE_SCALE);
            if (z > 32767) z = 32767;
            if (z < -32767) z = -32767;
            scaled[i] = z;
        }
        const votes = [0, 0, 0];
        for (let t = 0; t < TREES.length; t++) {
            const c = TREES[t](scaled);
            if (c >= 0 && c < 3) votes[c] += 1;
        }
        let rawDec = 0;
        if (votes[1] > votes[rawDec]) rawDec = 1;
        if (votes[2] > votes[rawDec]) rawDec = 2;
        const conf = votes[rawDec] / TREES.length;
        history[histIdx] = rawDec;
        histIdx = (histIdx + 1) % 3;
        const vc = [0, 0, 0];
        for (let i = 0; i < 3; i++) vc[history[i]] += 1;
        let finalDec = rawDec;
        for (let g = 0; g < 3; g++) {
            if (vc[g] >= 2) { finalDec = g; break; }
        }
        if (finalDec === 1) handPos += Math.max(act1Frac, act2Frac) * SPEED_RATE;
        else if (finalDec === 2) handPos -= act2Frac * SPEED_RATE;
        if (handPos < 0) handPos = 0;
        if (handPos > 100) handPos = 100;
        const latUs = Math.max(1, Math.round((performance.now() - t0) * 1000));
        return { intent: NAMES[finalDec], conf, pos: handPos, latUs, rms2: rms };
    }

    function reset() {
        history[0] = history[1] = history[2] = 0;
        histIdx = 0;
        handPos = 0.0;
    }

    window.TINYML_CH2_MODEL = {
        step, reset, restRms: REST_RMS, maxRms1: MAX_RMS_CH1, maxRms2: MAX_RMS_CH2, thZc: TH_ZC
    };
})();
